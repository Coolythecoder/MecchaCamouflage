using System.ComponentModel;
using System.Diagnostics;
using System.Globalization;
using System.Security.Cryptography;
using MecchaCamouflage.Core;

namespace MecchaCamouflage.Controller;

/// <summary>Read-only native research requests accepted by the current bridge protocol.</summary>
public enum ResearchProbeKind
{
    Replication,
    ReplicationPressure,
    ReplicationTexture
}

/// <summary>Explicit target selection for a read-only research texture export.</summary>
public enum ResearchTextureTarget
{
    ResolvedComponent,
    EventwatchMulticastPackedReceiver
}

/// <summary>
/// Explicit opt-in for a fresh, controller-owned research bridge. The event-watch sidecar must
/// exist before the injector loads the staged DLL, because the native bridge reads it only at
/// listener startup.
/// </summary>
public sealed record ResearchBridgeOptions(string EventWatchOutputPath);

/// <summary>Non-secret identity exported to research artifacts for correlation with event-watch output.</summary>
public sealed record ResearchBridgeIdentity(int ProcessId, Guid InstanceId, string BridgeHash, string BridgePath);

/// <summary>
/// Evidence attached to an invalidated bridge identity. Restoration confirmation is only set
/// after strict native status and authenticated teardown; target exit is tracked separately so
/// callers do not mistake process termination for a native restoration acknowledgement.
/// </summary>
public readonly record struct BridgeInvalidationInfo(
    bool TrueFlightRestorationConfirmed = false,
    bool PreviousTargetExited = false);

/// <summary>Creates the pre-injection, local-only sidecar used by the native event watcher.</summary>
public static class ResearchBridgeArtifacts
{
    public static string StageEventWatchSidecar(string bridgePath, string outputPath)
    {
        if (string.IsNullOrWhiteSpace(bridgePath))
            throw new ArgumentException("A staged bridge path is required.", nameof(bridgePath));
        if (string.IsNullOrWhiteSpace(outputPath))
            throw new ArgumentException("An event-watch output path is required.", nameof(outputPath));

        var normalizedBridgePath = Path.GetFullPath(bridgePath);
        if (!File.Exists(normalizedBridgePath))
            throw new FileNotFoundException("The staged bridge DLL is missing.", normalizedBridgePath);

        var normalizedOutputPath = Path.GetFullPath(outputPath);
        var outputDirectory = Path.GetDirectoryName(normalizedOutputPath);
        if (string.IsNullOrWhiteSpace(outputDirectory))
            throw new ArgumentException("The event-watch output path must have a parent directory.", nameof(outputPath));

        Directory.CreateDirectory(outputDirectory);
        var sidecarPath = normalizedBridgePath + ".eventwatch.path";
        File.WriteAllText(sidecarPath, normalizedOutputPath + Environment.NewLine, new System.Text.UTF8Encoding(encoderShouldEmitUTF8Identifier: false));
        return sidecarPath;
    }
}

/// <summary>
/// Stages and starts one uniquely named direct bridge per attempt. Existing bridge modules are
/// intentionally outside this service's control: they are neither enumerated, switched,
/// unloaded, nor used as a reason to require a game restart.
/// </summary>
public sealed class RuntimeBridgeService
{
    public static readonly TimeSpan BridgeProbeTimeout = TimeSpan.FromMilliseconds(300);

    private readonly AppPaths paths;
    private readonly RuntimeLog log;
    private readonly object bridgeStateGate = new();
    private readonly SemaphoreSlim bridgeMutationGate = new(1, 1);
    private BridgeInstance? activeInstance;
    private string waitingForProcessName = "";
    private string lastBridgeReadyLogKey = "";
    private bool bridgeReadyTimeoutLogged;
    private bool bridgeConnected;

    public RuntimeBridgeService(AppPaths paths, RuntimeLog log)
    {
        this.paths = paths;
        this.log = log;
    }

    /// <summary>
    /// Raised whenever the exact authenticated bridge that owned runtime state is disconnected,
    /// shut down, or replaced. Handlers must be non-blocking.
    /// </summary>
    public event Action<BridgeInvalidationInfo>? BridgeInvalidated;

    public string BridgePath
    {
        get
        {
            lock (bridgeStateGate)
                return activeInstance?.BridgePath ?? "";
        }
    }

    public string ProgressPath
    {
        get
        {
            lock (bridgeStateGate)
                return activeInstance?.ProgressPath ?? "";
        }
    }

    public bool IsConnected
    {
        get
        {
            lock (bridgeStateGate)
                return bridgeConnected;
        }
    }

    public bool HasActiveBridgeInstance
    {
        get
        {
            lock (bridgeStateGate)
                return activeInstance is not null;
        }
    }

    public ResearchBridgeIdentity? ActiveResearchBridgeIdentity
    {
        get
        {
            lock (bridgeStateGate)
            {
                var instance = activeInstance;
                return instance is null
                    ? null
                    : new ResearchBridgeIdentity(
                        instance.Target.ProcessId,
                        instance.InstanceId,
                        instance.ExpectedBridgeHash,
                        instance.BridgePath);
            }
        }
    }

    /// <summary>
    /// Resolves the configured process name for the current UI flow. Once selected, the exact
    /// <see cref="Process"/> identity is captured and passed to the injector; the injector never
    /// receives this name and never performs its own process-name lookup.
    /// </summary>
    public Process? FindGameProcess(string processName)
    {
        var name = Path.GetFileNameWithoutExtension(processName);
        return Process.GetProcessesByName(name).OrderBy(process => process.Id).FirstOrDefault();
    }

    public Task<BridgeReply> PingAsync(CancellationToken cancellationToken = default, TimeSpan? timeoutOverride = null) =>
        RequestActiveAsync(client => client.PingAsync(cancellationToken, timeoutOverride));

    public Task<BridgeReply> CancelPaintAsync(CancellationToken cancellationToken = default) =>
        RequestActiveAsync(client => client.CancelPaintAsync(cancellationToken));

    public Task<BridgeReply> SendPaintAsync(string payload, CancellationToken cancellationToken = default) =>
        RequestActiveAsync(client => client.RequestAsync(payload, cancellationToken));

    public Task<BridgeReply> SetTrueFlightAsync(
        bool enabled,
        CancellationToken cancellationToken = default) =>
        RequestCurrentActiveUnderMutationAsync(
            client => client.SetTrueFlightAsync(enabled, cancellationToken),
            cancellationToken);

    public Task<BridgeReply> GetTrueFlightStatusAsync(CancellationToken cancellationToken = default) =>
        RequestCurrentActiveUnderMutationAsync(
            client => client.GetTrueFlightStatusAsync(cancellationToken),
            cancellationToken);

    public Task<BridgeReply> SendTrueFlightHeartbeatAsync(CancellationToken cancellationToken = default) =>
        RequestCurrentActiveUnderMutationAsync(
            client => client.SendTrueFlightHeartbeatAsync(cancellationToken),
            cancellationToken);

    public bool IsReplyFromActiveBridge(BridgeReply reply)
    {
        if (!reply.Ok || reply.ProcessId is null || reply.InstanceId is null ||
            string.IsNullOrWhiteSpace(reply.BridgeHash) || reply.ProtocolVersion is null)
        {
            return false;
        }

        lock (bridgeStateGate)
        {
            var instance = activeInstance;
            return instance is not null &&
                   reply.ProcessId == instance.Target.ProcessId &&
                   reply.InstanceId == instance.InstanceId &&
                   string.Equals(reply.BridgeHash, instance.ExpectedBridgeHash, StringComparison.OrdinalIgnoreCase) &&
                   reply.ProtocolVersion == BridgeProtocolV1.Version;
        }
    }

    /// <summary>
    /// Applies state derived from a reply while the exact active-instance identity is locked.
    /// A replacement can only proceed after <paramref name="accept"/> returns and will then raise
    /// <see cref="BridgeInvalidated"/>, so an old reply cannot win a replacement race.
    /// </summary>
    public bool AcceptReplyFromActiveBridge(BridgeReply reply, Action accept)
    {
        ArgumentNullException.ThrowIfNull(accept);
        if (!reply.Ok || reply.ProcessId is null || reply.InstanceId is null ||
            string.IsNullOrWhiteSpace(reply.BridgeHash) || reply.ProtocolVersion is null)
        {
            return false;
        }

        lock (bridgeStateGate)
        {
            var instance = activeInstance;
            if (instance is null ||
                reply.ProcessId != instance.Target.ProcessId ||
                reply.InstanceId != instance.InstanceId ||
                !string.Equals(reply.BridgeHash, instance.ExpectedBridgeHash, StringComparison.OrdinalIgnoreCase) ||
                reply.ProtocolVersion != BridgeProtocolV1.Version)
            {
                return false;
            }
            accept();
            return true;
        }
    }

    /// <summary>
    /// Relays one typed process-memory operation to the already authenticated bridge
    /// in the exact selected game process. Callers cannot choose another PID.
    /// </summary>
    public Task<BridgeReply> SendModuleProcessMemoryAsync(
        string payload,
        CancellationToken cancellationToken = default)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(payload);
        return RequestActiveAsync(client => client.RequestAsync(
            payload,
            cancellationToken,
            TimeSpan.FromSeconds(15)));
    }

    /// <summary>
    /// Sends one whitelisted, authenticated research request through the controller-owned bridge.
    /// This does not create a second listener or bypass the per-instance HELLO handshake.
    /// </summary>
    public Task<BridgeReply> SendResearchProbeAsync(
        ResearchProbeKind kind,
        CancellationToken cancellationToken = default) =>
        SendResearchProbeAsync(kind, ResearchTextureTarget.ResolvedComponent, null, cancellationToken);

    public Task<BridgeReply> SendResearchProbeAsync(
        ResearchProbeKind kind,
        ResearchTextureTarget textureTarget,
        CancellationToken cancellationToken = default) =>
        SendResearchProbeAsync(kind, textureTarget, null, cancellationToken);

    /// <summary>
    /// Sends a research probe with an optional exact component pin. The event-watch receiver
    /// target requires this pin so a later multicast cannot silently replace the receiver that
    /// discovery observed.
    /// </summary>
    public Task<BridgeReply> SendResearchProbeAsync(
        ResearchProbeKind kind,
        ResearchTextureTarget textureTarget,
        string? expectedTextureComponent,
        CancellationToken cancellationToken = default) =>
        RequestActiveAsync(client => client.RequestAsync(
            ResearchProbePayload(kind, textureTarget, expectedTextureComponent),
            cancellationToken));

    public async Task<BridgeReply> ShutdownAsync(CancellationToken cancellationToken = default)
    {
        await bridgeMutationGate.WaitAsync(cancellationToken).ConfigureAwait(false);
        try
        {
            var result = await RequestActiveWithInstanceAsync(
                client => client.ShutdownAsync(cancellationToken)).ConfigureAwait(false);
            var reply = result.Reply;
            if (reply.Ok)
            {
                var hasRestorationStatus = TrueFlightProtocol.TryReadShutdownRestoration(
                    reply,
                    out var trueFlightRestored,
                    out var restorationError);
                if (hasRestorationStatus)
                    reply = reply with { TrueFlightRestored = trueFlightRestored };
                if (reply.Success && (!hasRestorationStatus || !trueFlightRestored))
                {
                    reply = reply with
                    {
                        Success = false,
                        Stage = "shutdown_restore_unconfirmed",
                        Message = hasRestorationStatus
                            ? "Native shutdown did not confirm True Flight restoration."
                            : restorationError
                    };
                }
            }
            var invalidated = false;
            // Once the exact bridge has authenticated a shutdown response, native teardown has
            // stopped that listener even when it truthfully reports an incomplete restoration.
            // Preserve the failure result, but never leave the stopped endpoint published.
            if (reply.Ok)
            {
                lock (bridgeStateGate)
                {
                    if (ReferenceEquals(activeInstance, result.Instance))
                    {
                        bridgeConnected = false;
                        activeInstance = null;
                        invalidated = true;
                    }
                }
            }
            if (invalidated)
            {
                NotifyBridgeInvalidated(new BridgeInvalidationInfo(
                    TrueFlightRestorationConfirmed: reply.TrueFlightRestored == true));
            }
            return reply;
        }
        finally
        {
            bridgeMutationGate.Release();
        }
    }

    public async Task<bool> EnsureReadyAsync(string processName, CancellationToken cancellationToken = default)
    {
        var process = FindGameProcess(processName);
        if (process is null)
        {
            MarkDisconnected();
            if (!string.Equals(waitingForProcessName, processName, StringComparison.OrdinalIgnoreCase))
            {
                log.Warn($"Game process: waiting for {processName}.");
                waitingForProcessName = processName;
            }
            return false;
        }

        using (process)
            return await EnsureReadyAsync(process, cancellationToken);
    }

    /// <summary>Starts a bridge for an explicitly selected PID after recapturing its identity.</summary>
    public async Task<bool> EnsureReadyAsync(int selectedProcessId, CancellationToken cancellationToken = default)
    {
        try
        {
            using var process = Process.GetProcessById(selectedProcessId);
            return await EnsureReadyAsync(process, cancellationToken);
        }
        catch (Exception ex) when (ex is ArgumentException or InvalidOperationException)
        {
            MarkDisconnected();
            DiagnosticsState.SetLastCode("MC-INJ-102", ex.Message);
            log.Warn($"Game process: selected pid={selectedProcessId} is no longer available.");
            return false;
        }
    }

    /// <summary>
    /// Starts one fresh, exact-PID bridge with event-watch armed before injection. This is
    /// deliberately separate from normal warmup so the research runner can validate its own
    /// event-watch identity and lifecycle.
    /// </summary>
    public async Task<bool> EnsureResearchReadyAsync(
        int selectedProcessId,
        ResearchBridgeOptions options,
        CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(options);
        lock (bridgeStateGate)
        {
            if (activeInstance is not null && bridgeConnected)
                throw new InvalidOperationException("A controller bridge is already active in this runner. Shut it down before starting another research bridge.");
        }

        try
        {
            using var process = Process.GetProcessById(selectedProcessId);
            var target = CaptureTargetIdentity(process);
            waitingForProcessName = "";
            return await InjectDirectInstanceAsync(target, options, cancellationToken);
        }
        catch (Exception ex) when (ex is ArgumentException or InvalidOperationException or Win32Exception or UnauthorizedAccessException)
        {
            MarkDisconnected();
            DiagnosticsState.SetLastCode("MC-INJ-102", ex.Message);
            log.Error("Research bridge: could not read the selected game process identity: " + FriendlyAccessFailure(ex.Message));
            return false;
        }
    }

    /// <summary>
    /// Starts a bridge for the exact process selected by the caller. The process instance is not
    /// retained; its PID, creation FILETIME, and executable path are captured once and passed to
    /// the injector for independent verification.
    /// </summary>
    public async Task<bool> EnsureReadyAsync(Process selectedProcess, CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(selectedProcess);
        TargetProcessIdentity target;
        try
        {
            target = CaptureTargetIdentity(selectedProcess);
        }
        catch (Exception ex) when (ex is Win32Exception or InvalidOperationException or UnauthorizedAccessException)
        {
            MarkDisconnected();
            DiagnosticsState.SetLastCode("MC-INJ-102", ex.Message);
            log.Error("Bridge: could not read the selected game process identity: " + FriendlyAccessFailure(ex.Message));
            return false;
        }

        return await EnsureReadyAsync(target, cancellationToken);
    }

    /// <summary>Uses an already captured exact identity; the injector verifies it again before injection.</summary>
    public async Task<bool> EnsureReadyAsync(TargetProcessIdentity target, CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(target);
        waitingForProcessName = "";
        var matchingInstance = MatchingActiveInstance(target);
        if (matchingInstance is not null)
        {
            var ping = await new BridgeClient(matchingInstance.Endpoint, matchingInstance.Target.ProcessId)
                .PingAsync(cancellationToken, BridgeProbeTimeout).ConfigureAwait(false);
            if (IsBridgeReadyForInstance(ping, matchingInstance))
            {
                bridgeReadyTimeoutLogged = false;
                if (RestoreConnectedState(matchingInstance))
                    return true;
            }
            MarkDisconnectedIfCurrent(matchingInstance);
        }

        return await InjectDirectInstanceAsync(target, null, cancellationToken);
    }

    private async Task<bool> InjectDirectInstanceAsync(
        TargetProcessIdentity target,
        ResearchBridgeOptions? researchOptions,
        CancellationToken cancellationToken)
    {
        await bridgeMutationGate.WaitAsync(cancellationToken).ConfigureAwait(false);
        try
        {
            cancellationToken.ThrowIfCancellationRequested();
            if (researchOptions is null)
            {
                var current = MatchingActiveInstance(target);
                if (current is not null)
                {
                    var ping = await new BridgeClient(current.Endpoint, current.Target.ProcessId)
                        .PingAsync(cancellationToken, BridgeProbeTimeout).ConfigureAwait(false);
                    if (IsBridgeReadyForInstance(ping, current))
                        return RestoreConnectedState(current);
                }
            }

            // Mutex ownership is thread-affine. Keep the complete critical section on one worker
            // thread so asynchronous injector/network continuations cannot release it elsewhere.
            return await Task.Run(
                () => InjectDirectInstanceOnMutexThread(target, researchOptions, cancellationToken),
                CancellationToken.None).ConfigureAwait(false);
        }
        finally
        {
            bridgeMutationGate.Release();
        }
    }

    private bool InjectDirectInstanceOnMutexThread(
        TargetProcessIdentity target,
        ResearchBridgeOptions? researchOptions,
        CancellationToken cancellationToken)
    {
        var mutexName = $@"Local\MecchaCamouflage.Inject.{target.ProcessId}";
        using var mutex = new Mutex(false, mutexName);
        var ownsMutex = false;
        try
        {
            try
            {
                ownsMutex = mutex.WaitOne(TimeSpan.FromSeconds(1));
            }
            catch (AbandonedMutexException)
            {
                ownsMutex = true;
            }
            if (!ownsMutex)
            {
                DiagnosticsState.SetBridgeInjection($"waiting for another direct injection pid={target.ProcessId}");
                return false;
            }

            BridgeInstance instance;
            try
            {
                instance = PrepareDirectBridgeInstance(target, researchOptions);
            }
            catch (Exception ex) when (ex is ArgumentException or UnauthorizedAccessException or IOException or DirectoryNotFoundException or FileNotFoundException)
            {
                MarkDisconnected();
                DiagnosticsState.SetLastCode("MC-RT-001", ex.Message);
                DiagnosticsState.SetBridgeInjection("direct bridge staging failed");
                log.Error("Bridge: runtime files could not be staged: " + FriendlyAccessFailure(ex.Message));
                return false;
            }

            BridgeInstance? replacedInstance;
            lock (bridgeStateGate)
                replacedInstance = activeInstance;
            var cleanupOutcome = PreparePreviousBridgeForReplacement(
                replacedInstance,
                cancellationToken);
            if (cleanupOutcome == BridgeReplacementCleanupOutcome.Blocked)
            {
                DiagnosticsState.SetLastCode(
                    "MC-RT-146",
                    "old bridge restoration and authenticated teardown were not confirmed");
                DiagnosticsState.SetBridgeInjection($"direct bridge replacement blocked pid={target.ProcessId}");
                return false;
            }
            if (replacedInstance is not null)
                UnpublishPreviousBridgeAfterCleanup(replacedInstance, cleanupOutcome);

            LogTargetProcess(target);
            DiagnosticsState.SetBridgeInjection($"direct-injecting pid={target.ProcessId} instance={instance.InstanceId:N}");
            var invocation = InvokeDirectInjectorAsync(instance, cancellationToken).GetAwaiter().GetResult();
            if (invocation.Canceled)
            {
                MarkDisconnected();
                DiagnosticsState.SetLastCode("MC-INJ-131", "injector wait was canceled; target memory ownership is indeterminate");
                DiagnosticsState.SetBridgeInjection($"direct injector canceled pid={target.ProcessId}");
                log.Warn("Bridge: injection was canceled while the target operation may still be running. Retry explicitly when ready.");
                return false;
            }
            if (!invocation.Parsed || invocation.Result is null || !invocation.Result.Matches(target.ProcessId, instance.InstanceId, instance.ExpectedBridgeHash))
            {
                MarkDisconnected();
                var result = invocation.Result;
                var detail = result?.Detail;
                if (string.IsNullOrWhiteSpace(detail))
                    detail = invocation.ParseError;
                var code = result?.State.Equals("indeterminate_timeout", StringComparison.OrdinalIgnoreCase) == true ? "MC-INJ-132" : "MC-INJ-130";
                DiagnosticsState.SetLastCode(code, detail ?? "injector did not return a matching direct bridge result");
                DiagnosticsState.SetBridgeInjection($"direct injection failed pid={target.ProcessId} state={result?.State ?? "protocol_error"}");
                log.Error("Bridge: direct injection failed: " + FriendlyInjectorFailure(invocation));
                return false;
            }

            instance.SetPort(invocation.Result.BoundPort!.Value);
            if (cancellationToken.IsCancellationRequested)
            {
                TryShutdownUnpublishedBridge(instance);
                DiagnosticsState.SetBridgeInjection($"direct bridge publish canceled pid={target.ProcessId}");
                return false;
            }
            var invalidated = false;
            lock (bridgeStateGate)
            {
                invalidated = activeInstance is not null && !ReferenceEquals(activeInstance, instance);
                activeInstance = instance;
                bridgeConnected = false;
            }
            if (invalidated)
                NotifyBridgeInvalidated();
            var ping = PingAsync(cancellationToken, TimeSpan.FromSeconds(3)).GetAwaiter().GetResult();
            if (IsBridgeReadyForInstance(ping, instance))
            {
                bridgeReadyTimeoutLogged = false;
                return RestoreConnectedState(instance);
            }

            MarkDisconnectedIfCurrent(instance);
            DiagnosticsState.SetLastCode("MC-INJ-145", ping.Message);
            DiagnosticsState.SetBridgeInjection($"direct bridge hello failed pid={target.ProcessId} instance={instance.InstanceId:N}");
            if (!bridgeReadyTimeoutLogged)
            {
                bridgeReadyTimeoutLogged = true;
                log.Error("Bridge: direct bridge started but its authenticated hello did not complete.");
            }
            return false;
        }
        finally
        {
            if (ownsMutex)
                mutex.ReleaseMutex();
        }
    }

    private BridgeInstance PrepareDirectBridgeInstance(TargetProcessIdentity target, ResearchBridgeOptions? researchOptions)
    {
        paths.EnsureBaseDirectories();
        var nativeRoot = PackagedAssets.ResolveRequiredAssetRoot(paths, "native", log);
        var profilesRoot = PackagedAssets.ResolveRequiredAssetRoot(paths, "mesh-profiles", log);
        var bridgeSource = ResolvePackagedNativeAsset(nativeRoot, "runtime-bridge.dll");
        var injectorSource = ResolvePackagedNativeAsset(nativeRoot, "runtime-injector.exe");
        if (!File.Exists(bridgeSource) || !File.Exists(injectorSource))
            throw new FileNotFoundException("Packaged direct bridge or injector is missing.");

        var instanceId = Guid.NewGuid();
        var token = RandomNumberGenerator.GetBytes(BridgeStartBlockV1.TokenLength);
        var hash = PackagedAssets.Sha256File(bridgeSource).ToLowerInvariant();
        var instanceDirectory = Path.Combine(paths.BridgeInstancesDirectory, BridgeInstanceNaming.CreateDirectoryName(instanceId));
        Directory.CreateDirectory(instanceDirectory);

        var bridgePath = Path.Combine(instanceDirectory, BridgeInstanceNaming.CreateBridgeFileName(hash, instanceId));
        var injectorPath = Path.Combine(instanceDirectory, "runtime-injector.exe");
        PackagedAssets.CopyIfInvalid(bridgeSource, bridgePath);
        PackagedAssets.CopyIfInvalid(injectorSource, injectorPath);
        CopyMeshProfiles(profilesRoot, instanceDirectory);
        if (researchOptions is not null)
            ResearchBridgeArtifacts.StageEventWatchSidecar(bridgePath, researchOptions.EventWatchOutputPath);

        var progressPath = bridgePath + ".progress.json";
        var instance = new BridgeInstance(target, instanceId, token, hash, bridgePath, injectorPath, progressPath);
        LogRuntimeFilesPrepared(instance);
        return instance;
    }

    private async Task<InjectorInvocation> InvokeDirectInjectorAsync(BridgeInstance instance, CancellationToken cancellationToken)
    {
        var start = new ProcessStartInfo(instance.InjectorPath)
        {
            UseShellExecute = false,
            CreateNoWindow = true,
            RedirectStandardInput = true,
            RedirectStandardError = true,
            RedirectStandardOutput = true
        };
        start.ArgumentList.Add("--direct");
        start.ArgumentList.Add(instance.Target.ProcessId.ToString(System.Globalization.CultureInfo.InvariantCulture));
        start.ArgumentList.Add(instance.Target.CreationTimeUtcFileTime.ToString(System.Globalization.CultureInfo.InvariantCulture));
        start.ArgumentList.Add(instance.Target.ExecutablePath);
        start.ArgumentList.Add(instance.BridgePath);

        var startBlock = BridgeStartBlockV1.Create(
            instance.Target.ProcessId,
            instance.InstanceId,
            instance.ConnectionToken,
            Convert.FromHexString(instance.ExpectedBridgeHash));
        Process? injector;
        try
        {
            injector = Process.Start(start);
        }
        catch (Exception ex) when (ex is Win32Exception or UnauthorizedAccessException or InvalidOperationException)
        {
            return new InjectorInvocation(false, false, null, ex.Message, "");
        }
        if (injector is null)
            return new InjectorInvocation(false, false, null, "could not start the direct injector", "");
        using (injector)
        {
            var stdoutTask = injector.StandardOutput.ReadToEndAsync();
            var stderrTask = injector.StandardError.ReadToEndAsync();

            try
            {
                await injector.StandardInput.BaseStream.WriteAsync(startBlock.Serialize(), cancellationToken);
                await injector.StandardInput.BaseStream.FlushAsync(cancellationToken);
                injector.StandardInput.Close();
                await injector.WaitForExitAsync(cancellationToken);
            }
            catch (OperationCanceledException)
            {
                TryCloseStandardInput(injector);
                _ = ObserveInjectorOutputAsync(stdoutTask, stderrTask);
                return new InjectorInvocation(true, false, null, "injector operation canceled", "");
            }
            catch (Exception ex) when (ex is IOException or Win32Exception or InvalidOperationException)
            {
                TryCloseStandardInput(injector);
                _ = ObserveInjectorOutputAsync(stdoutTask, stderrTask);
                return new InjectorInvocation(false, false, null, ex.Message, "");
            }

            var stdout = await stdoutTask;
            var stderr = await stderrTask;
            LogInjectorOutput(stdout, stderr);
            if (!InjectorResultV1.TryParseFinal(stdout, out var result, out var parseError))
                return new InjectorInvocation(false, false, null, parseError, stderr);
            return new InjectorInvocation(false, true, result, "", stderr);
        }
    }

    private async Task<BridgeReply> RequestActiveAsync(Func<BridgeClient, Task<BridgeReply>> request) =>
        (await RequestActiveWithInstanceAsync(request)).Reply;

    private async Task<BridgeReply> RequestCurrentActiveUnderMutationAsync(
        Func<BridgeClient, Task<BridgeReply>> request,
        CancellationToken cancellationToken)
    {
        await bridgeMutationGate.WaitAsync(cancellationToken).ConfigureAwait(false);
        try
        {
            return await RequestCurrentActiveAsync(request).ConfigureAwait(false);
        }
        finally
        {
            bridgeMutationGate.Release();
        }
    }

    private async Task<BridgeReply> RequestCurrentActiveAsync(
        Func<BridgeClient, Task<BridgeReply>> request)
    {
        var result = await RequestActiveWithInstanceAsync(request);
        if (result.Instance is null || !result.Reply.Ok)
            return result.Reply;

        lock (bridgeStateGate)
        {
            if (ReferenceEquals(activeInstance, result.Instance))
                return result.Reply;
        }

        return new BridgeReply(
            false,
            false,
            "stale_bridge",
            "The bridge changed before the True Flight response was accepted.",
            result.Reply.Raw,
            result.Reply.ProcessId,
            result.Reply.InstanceId,
            result.Reply.BridgeHash,
            result.Reply.ProtocolVersion);
    }

    private async Task<ActiveBridgeRequest> RequestActiveWithInstanceAsync(Func<BridgeClient, Task<BridgeReply>> request)
    {
        BridgeInstance? instance;
        lock (bridgeStateGate)
            instance = activeInstance;
        if (instance?.Port is not int)
            return new ActiveBridgeRequest(instance, new BridgeReply(false, false, "not_connected", "Bridge is not connected.", ""));
        var reply = await request(new BridgeClient(instance.Endpoint, instance.Target.ProcessId));
        var invalidated = false;
        lock (bridgeStateGate)
        {
            if (ReferenceEquals(activeInstance, instance))
            {
                var nextConnected = IsBridgeReadyForInstance(reply, instance) ||
                    (reply.Ok && reply.InstanceId == instance.InstanceId);
                invalidated = bridgeConnected && !nextConnected;
                bridgeConnected = nextConnected;
            }
        }
        if (invalidated)
            NotifyBridgeInvalidated();
        return new ActiveBridgeRequest(instance, reply);
    }

    private enum BridgeReplacementCleanupOutcome
    {
        NotRequired,
        Blocked,
        RestorationAndTeardownConfirmed,
        PreviousProcessExited
    }

    private enum ExactTargetLiveness
    {
        Live,
        NoLongerLive,
        Unverifiable
    }

    private BridgeReplacementCleanupOutcome PreparePreviousBridgeForReplacement(
        BridgeInstance? previous,
        CancellationToken cancellationToken)
    {
        if (previous is null)
            return BridgeReplacementCleanupOutcome.NotRequired;

        var liveness = GetExactTargetLiveness(previous.Target);
        if (liveness == ExactTargetLiveness.NoLongerLive)
        {
            log.Info(
                $"Bridge: previous target pid={previous.Target.ProcessId} no longer matches its captured process identity; " +
                "the stale bridge can be unpublished without contacting its dead endpoint.");
            return BridgeReplacementCleanupOutcome.PreviousProcessExited;
        }
        if (previous.Port is not int)
        {
            log.Warn(
                $"Bridge: previous target pid={previous.Target.ProcessId} is still live or unverifiable, " +
                "but its authenticated endpoint is unavailable; replacement remains blocked.");
            return BridgeReplacementCleanupOutcome.Blocked;
        }
        if (liveness == ExactTargetLiveness.Unverifiable)
        {
            log.Warn(
                $"Bridge: previous target pid={previous.Target.ProcessId} could not be reverified; " +
                "authenticated restoration and teardown are still required before replacement.");
        }

        try
        {
            // Direct injection runs on its dedicated mutex worker, never the UI thread. Restore
            // flight and tear down every old owned hook before loading the replacement DLL.
            var client = new BridgeClient(previous.Endpoint, previous.Target.ProcessId);
            var reply = client
                .SetTrueFlightAsync(false, cancellationToken, TimeSpan.FromSeconds(3))
                .GetAwaiter()
                .GetResult();
            if (!TrueFlightProtocol.TryReadStatus(reply, out var status, out var error))
            {
                return BlockReplacementUnlessPreviousExited(
                    previous,
                    "True Flight: old bridge restoration was not confirmed before replacement: " + error);
            }
            var deadline = DateTimeOffset.UtcNow + TimeSpan.FromSeconds(3);
            while (!status.IsRestored && status.Restoring && DateTimeOffset.UtcNow < deadline)
            {
                cancellationToken.ThrowIfCancellationRequested();
                Thread.Sleep(50);
                reply = client
                    .GetTrueFlightStatusAsync(cancellationToken, TimeSpan.FromSeconds(1))
                    .GetAwaiter()
                    .GetResult();
                if (!TrueFlightProtocol.TryReadStatus(reply, out status, out error))
                {
                    return BlockReplacementUnlessPreviousExited(
                        previous,
                        "True Flight: old bridge restoration status was not confirmed before replacement: " + error);
                }
            }
            if (!status.IsRestored)
            {
                return BlockReplacementUnlessPreviousExited(
                    previous,
                    "True Flight: old bridge did not confirm restoration before replacement.");
            }
            reply = client
                .ShutdownAsync(cancellationToken, TimeSpan.FromSeconds(15))
                .GetAwaiter()
                .GetResult();
            if (!TrueFlightProtocol.TryReadShutdownRestored(reply, out _, out error))
            {
                return BlockReplacementUnlessPreviousExited(
                    previous,
                    "Bridge: old instance teardown was not confirmed before replacement: " + error);
            }
            return BridgeReplacementCleanupOutcome.RestorationAndTeardownConfirmed;
        }
        catch (OperationCanceledException)
        {
            log.Warn("Bridge: old instance restoration or teardown was canceled before replacement.");
            return BridgeReplacementCleanupOutcome.Blocked;
        }
        catch (Exception ex)
        {
            return BlockReplacementUnlessPreviousExited(
                previous,
                "Bridge: old instance restoration or teardown failed before replacement: " + ex.Message);
        }
    }

    private BridgeReplacementCleanupOutcome BlockReplacementUnlessPreviousExited(
        BridgeInstance previous,
        string failure)
    {
        if (GetExactTargetLiveness(previous.Target) == ExactTargetLiveness.NoLongerLive)
        {
            log.Info(
                $"Bridge: previous target pid={previous.Target.ProcessId} exited during cleanup; " +
                "the stale bridge can be unpublished without endpoint confirmation.");
            return BridgeReplacementCleanupOutcome.PreviousProcessExited;
        }
        log.Warn(failure);
        return BridgeReplacementCleanupOutcome.Blocked;
    }

    private static ExactTargetLiveness GetExactTargetLiveness(TargetProcessIdentity target)
    {
        Process process;
        try
        {
            process = Process.GetProcessById(target.ProcessId);
        }
        catch (ArgumentException)
        {
            return ExactTargetLiveness.NoLongerLive;
        }
        catch (Exception ex) when (
            ex is InvalidOperationException or Win32Exception or UnauthorizedAccessException or
                NotSupportedException)
        {
            return ExactTargetLiveness.Unverifiable;
        }

        using (process)
        {
            try
            {
                if (process.HasExited)
                    return ExactTargetLiveness.NoLongerLive;
                var creationTime = process.StartTime.ToUniversalTime().ToFileTimeUtc();
                if (creationTime != target.CreationTimeUtcFileTime)
                    return ExactTargetLiveness.NoLongerLive;
            }
            catch (InvalidOperationException)
            {
                try
                {
                    return process.HasExited
                        ? ExactTargetLiveness.NoLongerLive
                        : ExactTargetLiveness.Unverifiable;
                }
                catch (Exception)
                {
                    return ExactTargetLiveness.Unverifiable;
                }
            }
            catch (Exception ex) when (
                ex is ArgumentException or Win32Exception or UnauthorizedAccessException or
                    NotSupportedException)
            {
                return ExactTargetLiveness.Unverifiable;
            }

            try
            {
                var executablePath = process.MainModule?.FileName;
                if (string.IsNullOrWhiteSpace(executablePath))
                    return ExactTargetLiveness.Unverifiable;
                executablePath = Path.GetFullPath(executablePath);
                return string.Equals(
                    executablePath,
                    target.ExecutablePath,
                    StringComparison.OrdinalIgnoreCase)
                    ? ExactTargetLiveness.Live
                    : ExactTargetLiveness.Unverifiable;
            }
            catch (Exception ex) when (
                ex is ArgumentException or Win32Exception or UnauthorizedAccessException or
                    NotSupportedException or IOException)
            {
                return ExactTargetLiveness.Unverifiable;
            }
        }
    }

    private void UnpublishPreviousBridgeAfterCleanup(
        BridgeInstance instance,
        BridgeReplacementCleanupOutcome cleanupOutcome)
    {
        if (cleanupOutcome is BridgeReplacementCleanupOutcome.Blocked or
            BridgeReplacementCleanupOutcome.NotRequired)
        {
            return;
        }
        var invalidation = cleanupOutcome switch
        {
            BridgeReplacementCleanupOutcome.RestorationAndTeardownConfirmed =>
                new BridgeInvalidationInfo(TrueFlightRestorationConfirmed: true),
            BridgeReplacementCleanupOutcome.PreviousProcessExited =>
                new BridgeInvalidationInfo(PreviousTargetExited: true),
            _ => default
        };
        UnpublishTornDownBridge(instance, invalidation);
    }

    private void UnpublishTornDownBridge(
        BridgeInstance instance,
        BridgeInvalidationInfo invalidation)
    {
        var invalidated = false;
        lock (bridgeStateGate)
        {
            if (ReferenceEquals(activeInstance, instance))
            {
                activeInstance = null;
                bridgeConnected = false;
                invalidated = true;
            }
        }
        if (invalidated)
            NotifyBridgeInvalidated(invalidation);
    }

    private void TryShutdownUnpublishedBridge(BridgeInstance instance)
    {
        if (instance.Port is not int)
            return;
        try
        {
            _ = new BridgeClient(instance.Endpoint, instance.Target.ProcessId)
                .ShutdownAsync(CancellationToken.None, TimeSpan.FromSeconds(2))
                .GetAwaiter()
                .GetResult();
        }
        catch (Exception ex)
        {
            log.Warn("Bridge: unpublished replacement shutdown failed: " + ex.Message);
        }
    }

    private static string ResearchProbePayload(
        ResearchProbeKind kind,
        ResearchTextureTarget textureTarget,
        string? expectedTextureComponent) => kind switch
    {
        ResearchProbeKind.Replication => "{\"type\":\"paint_replication_probe\"}",
        ResearchProbeKind.ReplicationPressure => "{\"type\":\"paint_replication_pressure_probe\"}",
        ResearchProbeKind.ReplicationTexture => ResearchTextureProbePayload(textureTarget, expectedTextureComponent),
        _ => throw new ArgumentOutOfRangeException(nameof(kind), kind, "Unsupported research probe.")
    };

    private static string ResearchTextureProbePayload(
        ResearchTextureTarget textureTarget,
        string? expectedTextureComponent) => textureTarget switch
    {
        ResearchTextureTarget.ResolvedComponent when string.IsNullOrWhiteSpace(expectedTextureComponent) =>
            "{\"type\":\"paint_replication_texture_probe\",\"research_texture_target\":\"resolved\"}",
        ResearchTextureTarget.ResolvedComponent => throw new ArgumentException(
            "A texture component pin is only supported for an event-watch multicast receiver.",
            nameof(expectedTextureComponent)),
        ResearchTextureTarget.EventwatchMulticastPackedReceiver =>
            "{\"type\":\"paint_replication_texture_probe\",\"research_texture_target\":\"eventwatch_multicast_packed_receiver\",\"research_texture_expected_component\":\"" +
            NormalizeNonZeroHexAddress(expectedTextureComponent) + "\"}",
        _ => throw new ArgumentOutOfRangeException(nameof(textureTarget), textureTarget, "Unsupported research texture target.")
    };

    private static string NormalizeNonZeroHexAddress(string? value)
    {
        if (string.IsNullOrWhiteSpace(value) || value.Length < 3 ||
            value[0] != '0' || (value[1] != 'x' && value[1] != 'X') ||
            !ulong.TryParse(value[2..], NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out var address) ||
            address == 0)
        {
            throw new ArgumentException(
                "The event-watch texture target requires a non-zero hexadecimal component address.",
                nameof(value));
        }
        return "0x" + address.ToString("x", CultureInfo.InvariantCulture);
    }

    private static bool IsBridgeReadyForInstance(BridgeReply reply, BridgeInstance instance) =>
        reply.Ok &&
        reply.Success &&
        reply.ProcessId == instance.Target.ProcessId &&
        reply.InstanceId == instance.InstanceId &&
        string.Equals(reply.BridgeHash, instance.ExpectedBridgeHash, StringComparison.OrdinalIgnoreCase) &&
        reply.ProtocolVersion == BridgeProtocolV1.Version;

    private BridgeInstance? MatchingActiveInstance(TargetProcessIdentity target)
    {
        lock (bridgeStateGate)
        {
            var instance = activeInstance;
            return instance is not null &&
                   instance.Target.ProcessId == target.ProcessId &&
                   instance.Target.CreationTimeUtcFileTime == target.CreationTimeUtcFileTime &&
                   string.Equals(instance.Target.ExecutablePath, target.ExecutablePath, StringComparison.OrdinalIgnoreCase) &&
                   instance.Port is not null
                ? instance
                : null;
        }
    }

    private static TargetProcessIdentity CaptureTargetIdentity(Process process)
    {
        if (process.HasExited)
            throw new InvalidOperationException("The selected game process exited.");
        var executablePath = process.MainModule?.FileName;
        if (string.IsNullOrWhiteSpace(executablePath))
            throw new InvalidOperationException("The selected game executable path is unavailable.");
        return TargetProcessIdentity.Create(process.Id, process.StartTime.ToUniversalTime().ToFileTimeUtc(), executablePath);
    }

    private static string ResolvePackagedNativeAsset(string root, string fileName)
    {
        var inNativeDirectory = Path.Combine(root, "native", fileName);
        return File.Exists(inNativeDirectory) ? inNativeDirectory : Path.Combine(root, fileName);
    }

    private static void CopyMeshProfiles(string profilesRoot, string instanceDirectory)
    {
        var source = Path.Combine(profilesRoot, "mesh-profiles");
        if (!Directory.Exists(source))
            return;
        var target = Path.Combine(instanceDirectory, "mesh-profiles");
        Directory.CreateDirectory(target);
        foreach (var file in Directory.EnumerateFiles(source, "*.json", SearchOption.TopDirectoryOnly))
            PackagedAssets.CopyIfInvalid(file, Path.Combine(target, Path.GetFileName(file)));
    }

    private void MarkDisconnectedIfCurrent(BridgeInstance instance)
    {
        var invalidated = false;
        lock (bridgeStateGate)
        {
            if (ReferenceEquals(activeInstance, instance))
            {
                bridgeConnected = false;
                invalidated = true;
            }
        }
        if (invalidated)
            NotifyBridgeInvalidated();
    }

    private void MarkDisconnected()
    {
        var invalidated = false;
        lock (bridgeStateGate)
        {
            invalidated = activeInstance is not null;
            bridgeConnected = false;
        }
        if (invalidated)
            NotifyBridgeInvalidated();
    }

    private void NotifyBridgeInvalidated(BridgeInvalidationInfo invalidation = default)
    {
        try
        {
            BridgeInvalidated?.Invoke(invalidation);
        }
        catch (Exception ex)
        {
            log.Warn("Bridge invalidation handler failed: " + ex.Message);
        }
    }

    private bool RestoreConnectedState(BridgeInstance instance)
    {
        var shouldLog = false;
        lock (bridgeStateGate)
        {
            if (!ReferenceEquals(activeInstance, instance))
                return false;
            bridgeConnected = true;
            var key = $"{instance.Target.ProcessId}:{instance.InstanceId:N}:{instance.Port}";
            if (!string.Equals(lastBridgeReadyLogKey, key, StringComparison.Ordinal))
            {
                lastBridgeReadyLogKey = key;
                shouldLog = true;
            }
        }
        if (!shouldLog)
            return true;
        DiagnosticsState.SetBridgeInjection($"ready pid={instance.Target.ProcessId} instance={instance.InstanceId:N} port={instance.Port}");
        log.Info($"Bridge: connected to direct instance in game process pid={instance.Target.ProcessId}.");
        return true;
    }

    private void LogRuntimeFilesPrepared(BridgeInstance instance)
    {
        log.Info("Bridge: staged direct instance.");
        if (!ResearchArtifactsEnabled())
            return;
        LogRuntimeFileDetails("bridge", instance.BridgePath);
        LogRuntimeFileDetails("injector", instance.InjectorPath);
    }

    private void LogTargetProcess(TargetProcessIdentity target)
    {
        log.Info($"Game process: selected pid={target.ProcessId}.");
        if (ResearchArtifactsEnabled())
            log.Info($"Game process detail: created={DateTimeOffset.FromFileTime(target.CreationTimeUtcFileTime):O} path={target.ExecutablePath}");
    }

    private void LogRuntimeFileDetails(string label, string path)
    {
        var info = new FileInfo(path);
        log.Info($"Bridge detail: {label} {path} ({info.Length} bytes sha256={PackagedAssets.Sha256File(path)[..16]})");
    }

    private void LogInjectorOutput(string stdout, string stderr)
    {
        if (ResearchArtifactsEnabled())
        {
            foreach (var line in SplitLines(stdout))
                log.Info("Bridge detail: injector " + line);
        }
        foreach (var line in SplitLines(stderr))
            log.Warn("Bridge detail: injector " + line);
    }

    private static async Task ObserveInjectorOutputAsync(Task<string> stdoutTask, Task<string> stderrTask)
    {
        try
        {
            await Task.WhenAll(stdoutTask, stderrTask);
        }
        catch
        {
            // The process and its remote work are deliberately not terminated on host cancellation.
        }
    }

    private static void TryCloseStandardInput(Process injector)
    {
        try { injector.StandardInput.Close(); } catch { }
    }

    private static IEnumerable<string> SplitLines(string value) =>
        value.Split(new[] { "\r\n", "\n" }, StringSplitOptions.RemoveEmptyEntries)
            .Select(line => line.Trim())
            .Where(line => line.Length > 0);

    private static string FriendlyInjectorFailure(InjectorInvocation invocation)
    {
        if (invocation.Result?.State.Equals("indeterminate_timeout", StringComparison.OrdinalIgnoreCase) == true)
            return "the remote operation did not finish. Its target memory was intentionally retained; retry explicitly after confirming the game is responsive.";
        var detail = invocation.Result?.Detail;
        if (string.IsNullOrWhiteSpace(detail))
            detail = invocation.ParseError;
        if (string.IsNullOrWhiteSpace(detail))
            detail = invocation.StandardError;
        var lower = detail.ToLowerInvariant();
        if (lower.Contains("access denied") || lower.Contains("win32=5"))
            return "access denied while opening the selected game process. Run Meccha Mod Menu with the same privileges as the game, or try Run as administrator.";
        return detail;
    }

    private static string FriendlyAccessFailure(string message)
    {
        var lower = message.ToLowerInvariant();
        if (lower.Contains("access") || lower.Contains("permission") || lower.Contains("denied"))
            return message + " Run Meccha Mod Menu with access to its runtime folder.";
        return message;
    }

    private static bool ResearchArtifactsEnabled() => BuildFeatures.ResearchArtifactsEnabled;

    private sealed record ActiveBridgeRequest(BridgeInstance? Instance, BridgeReply Reply);
    private sealed record InjectorInvocation(bool Canceled, bool Parsed, InjectorResultV1? Result, string ParseError, string StandardError);
}
