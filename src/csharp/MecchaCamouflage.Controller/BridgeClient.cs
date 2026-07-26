using System.Net.Sockets;
using System.Text;
using System.Text.Json;

namespace MecchaCamouflage.Controller;

public sealed record BridgeReply(
    bool Ok,
    bool Success,
    string Stage,
    string Message,
    string Raw,
    int? ProcessId = null,
    Guid? InstanceId = null,
    string? BridgeHash = null,
    uint? ProtocolVersion = null,
    bool? TrueFlightRestored = null);

public sealed record TrueFlightNativeStatus(
    bool Enabled,
    bool Restoring,
    bool RestoreConfirmed,
    bool NetworkBackendReady,
    bool NetworkSessionDetected,
    bool NetworkTransportObserved,
    bool ServerReplyObserved,
    bool ServerAccepted,
    string ServerAcceptance,
    bool OnlineVerified,
    string AuthorityConfirmation,
    string ReplicationRoute,
    bool NetworkPayloadSchemaValid,
    bool ExactFlyingInputSubmitted,
    int OutboundFlyingServerFrame,
    int AuthoritativeFlyingServerFrame,
    bool AuthoritativeConfirmationFresh)
{
    public const string ExpectedReplicationRoute = "mover_suggested_movement_mode_input";
    public const string AcceptanceNotObserved = "not_observed";
    public const string AcceptanceRemoteReplyUnconfirmed = "remote_reply_observed_unconfirmed";
    public const string AcceptanceLocalAuthorityConfirmed = "local_authority_mode_confirmed";
    public const string AcceptanceRemoteServerModeConfirmed = "remote_server_mode_confirmed";

    public static TrueFlightNativeStatus Unknown { get; } = new(
        Enabled: false,
        Restoring: false,
        RestoreConfirmed: false,
        NetworkBackendReady: false,
        NetworkSessionDetected: false,
        NetworkTransportObserved: false,
        ServerReplyObserved: false,
        ServerAccepted: false,
        ServerAcceptance: AcceptanceNotObserved,
        OnlineVerified: false,
        AuthorityConfirmation: "unknown",
        ReplicationRoute: "unknown",
        NetworkPayloadSchemaValid: false,
        ExactFlyingInputSubmitted: false,
        OutboundFlyingServerFrame: -1,
        AuthoritativeFlyingServerFrame: -1,
        AuthoritativeConfirmationFresh: false);

    public static TrueFlightNativeStatus Restored { get; } = Unknown with
    {
        RestoreConfirmed = true
    };

    public bool IsRestored => !Enabled && !Restoring && RestoreConfirmed;

    public bool LocalAuthorityAcceptanceConfirmed =>
        Enabled &&
        NetworkBackendReady &&
        NetworkSessionDetected &&
        ServerAccepted &&
        !OnlineVerified &&
        string.Equals(
            ServerAcceptance,
            AcceptanceLocalAuthorityConfirmed,
            StringComparison.Ordinal) &&
        string.Equals(
            AuthorityConfirmation,
            AcceptanceLocalAuthorityConfirmed,
            StringComparison.Ordinal);

    public bool RemoteOnlineAcceptanceConfirmed =>
        Enabled &&
        NetworkBackendReady &&
        NetworkPayloadSchemaValid &&
        NetworkSessionDetected &&
        NetworkTransportObserved &&
        ExactFlyingInputSubmitted &&
        OutboundFlyingServerFrame >= 0 &&
        ServerReplyObserved &&
        AuthoritativeFlyingServerFrame > OutboundFlyingServerFrame &&
        AuthoritativeConfirmationFresh &&
        ServerAccepted &&
        OnlineVerified &&
        string.Equals(
            ServerAcceptance,
            AcceptanceRemoteServerModeConfirmed,
            StringComparison.Ordinal) &&
        string.Equals(
            AuthorityConfirmation,
            AcceptanceRemoteServerModeConfirmed,
            StringComparison.Ordinal);

    public bool AuthoritativeAcceptanceConfirmed =>
        LocalAuthorityAcceptanceConfirmed || RemoteOnlineAcceptanceConfirmed;
}

public static class TrueFlightProtocol
{
    private static readonly string[] RequiredStatusFields =
    [
        "enabled",
        "restoring",
        "restore_confirmed",
        "network_backend_ready",
        "network_session_detected",
        "network_transport_observed",
        "server_reply_observed",
        "server_accepted",
        "server_acceptance",
        "online_verified",
        "authority_confirmation",
        "replication_route",
        "network_payload_schema_valid",
        "exact_flying_input_submitted",
        "outbound_flying_server_frame",
        "authoritative_flying_server_frame",
        "authoritative_confirmation_fresh"
    ];

    public static bool TryReadStatus(
        BridgeReply reply,
        out TrueFlightNativeStatus status,
        out string error)
    {
        status = TrueFlightNativeStatus.Unknown;
        error = "";
        if (!reply.Ok || !reply.Success)
        {
            error = string.IsNullOrWhiteSpace(reply.Message)
                ? "The native True Flight request failed."
                : reply.Message;
            return false;
        }

        try
        {
            using var document = JsonDocument.Parse(reply.Raw);
            var root = document.RootElement;
            if (root.ValueKind != JsonValueKind.Object ||
                root.EnumerateObject().Count(property => property.NameEquals("metadata")) != 1 ||
                !root.TryGetProperty("metadata", out var metadata) ||
                metadata.ValueKind != JsonValueKind.Object)
            {
                error = "The native True Flight response did not contain one strict metadata object.";
                return false;
            }

            foreach (var field in RequiredStatusFields)
            {
                if (metadata.EnumerateObject().Count(property => property.NameEquals(field)) != 1)
                {
                    error = $"The native True Flight response did not contain exactly one metadata.{field} field.";
                    return false;
                }
            }

            if (!TryReadStrictBoolean(metadata, "enabled", out var enabled) ||
                !TryReadStrictBoolean(metadata, "restoring", out var restoring) ||
                !TryReadStrictBoolean(metadata, "restore_confirmed", out var restoreConfirmed) ||
                !TryReadStrictBoolean(metadata, "network_backend_ready", out var networkBackendReady) ||
                !TryReadStrictBoolean(metadata, "network_session_detected", out var networkSessionDetected) ||
                !TryReadStrictBoolean(metadata, "network_transport_observed", out var networkTransportObserved) ||
                !TryReadStrictBoolean(metadata, "server_reply_observed", out var serverReplyObserved) ||
                !TryReadStrictBoolean(metadata, "server_accepted", out var serverAccepted) ||
                !TryReadStrictString(metadata, "server_acceptance", out var serverAcceptance) ||
                !TryReadStrictBoolean(metadata, "online_verified", out var onlineVerified) ||
                !TryReadStrictString(metadata, "authority_confirmation", out var authorityConfirmation) ||
                !TryReadStrictString(metadata, "replication_route", out var replicationRoute) ||
                !TryReadStrictBoolean(metadata, "network_payload_schema_valid", out var networkPayloadSchemaValid) ||
                !TryReadStrictBoolean(metadata, "exact_flying_input_submitted", out var exactFlyingInputSubmitted) ||
                !TryReadStrictInt32(metadata, "outbound_flying_server_frame", out var outboundFlyingServerFrame) ||
                !TryReadStrictInt32(
                    metadata,
                    "authoritative_flying_server_frame",
                    out var authoritativeFlyingServerFrame) ||
                !TryReadStrictBoolean(
                    metadata,
                    "authoritative_confirmation_fresh",
                    out var authoritativeConfirmationFresh))
            {
                error = "The native True Flight response contained an invalid required status field.";
                return false;
            }
            if (!string.Equals(
                    replicationRoute,
                    TrueFlightNativeStatus.ExpectedReplicationRoute,
                    StringComparison.Ordinal))
            {
                error = "The native True Flight response reported an unsupported replication route.";
                return false;
            }
            if ((enabled && restoring) || (restoreConfirmed && (enabled || restoring)))
            {
                error = "The native True Flight response contained an inconsistent restoration state.";
                return false;
            }
            const int MaximumReasonablePhysicsFrame = 1_500_000_000;
            if (outboundFlyingServerFrame < -1 ||
                authoritativeFlyingServerFrame < -1 ||
                outboundFlyingServerFrame > MaximumReasonablePhysicsFrame ||
                authoritativeFlyingServerFrame > MaximumReasonablePhysicsFrame ||
                (exactFlyingInputSubmitted &&
                    (!enabled || !networkPayloadSchemaValid || !networkSessionDetected ||
                     !networkTransportObserved || outboundFlyingServerFrame < 0)) ||
                (!exactFlyingInputSubmitted && outboundFlyingServerFrame != -1) ||
                (authoritativeFlyingServerFrame >= 0 &&
                    (!enabled || !networkPayloadSchemaValid || !exactFlyingInputSubmitted ||
                     !serverReplyObserved)) ||
                (authoritativeConfirmationFresh &&
                    (outboundFlyingServerFrame < 0 ||
                     authoritativeFlyingServerFrame <= outboundFlyingServerFrame)))
            {
                error = "The native True Flight response contained inconsistent causal frame evidence.";
                return false;
            }
            if ((enabled && !networkBackendReady) ||
                (networkTransportObserved && (!enabled || !networkBackendReady || !networkSessionDetected)) ||
                (serverReplyObserved && !networkTransportObserved) ||
                (serverAccepted && !networkSessionDetected) ||
                (onlineVerified && (!enabled || !networkBackendReady || !networkSessionDetected ||
                                    !networkTransportObserved || !serverReplyObserved || !serverAccepted)) ||
                (!enabled && (networkTransportObserved || serverReplyObserved || serverAccepted ||
                              onlineVerified ||
                              !string.Equals(
                                  serverAcceptance,
                                  TrueFlightNativeStatus.AcceptanceNotObserved,
                                  StringComparison.Ordinal))))
            {
                error = "The native True Flight response contained inconsistent network evidence.";
                return false;
            }

            var acceptanceValid = serverAcceptance switch
            {
                TrueFlightNativeStatus.AcceptanceNotObserved =>
                    !serverReplyObserved && !serverAccepted && !onlineVerified &&
                    string.Equals(
                        authorityConfirmation,
                        TrueFlightNativeStatus.AcceptanceNotObserved,
                        StringComparison.Ordinal),
                TrueFlightNativeStatus.AcceptanceRemoteReplyUnconfirmed =>
                    enabled && networkBackendReady && networkSessionDetected && networkTransportObserved &&
                    serverReplyObserved && !serverAccepted && !onlineVerified &&
                    string.Equals(
                        authorityConfirmation,
                        TrueFlightNativeStatus.AcceptanceRemoteReplyUnconfirmed,
                        StringComparison.Ordinal),
                TrueFlightNativeStatus.AcceptanceLocalAuthorityConfirmed =>
                    enabled && networkBackendReady && networkSessionDetected && serverAccepted &&
                    !onlineVerified &&
                    string.Equals(
                        authorityConfirmation,
                        TrueFlightNativeStatus.AcceptanceLocalAuthorityConfirmed,
                        StringComparison.Ordinal),
                TrueFlightNativeStatus.AcceptanceRemoteServerModeConfirmed =>
                    enabled && networkBackendReady && networkPayloadSchemaValid &&
                    networkSessionDetected && networkTransportObserved && exactFlyingInputSubmitted &&
                    outboundFlyingServerFrame >= 0 && serverReplyObserved &&
                    authoritativeFlyingServerFrame > outboundFlyingServerFrame &&
                    authoritativeConfirmationFresh && serverAccepted && onlineVerified &&
                    string.Equals(
                        authorityConfirmation,
                        TrueFlightNativeStatus.AcceptanceRemoteServerModeConfirmed,
                        StringComparison.Ordinal),
                _ => false
            };
            var acceptanceClaimsServerAccepted =
                string.Equals(
                    serverAcceptance,
                    TrueFlightNativeStatus.AcceptanceLocalAuthorityConfirmed,
                    StringComparison.Ordinal) ||
                string.Equals(
                    serverAcceptance,
                    TrueFlightNativeStatus.AcceptanceRemoteServerModeConfirmed,
                    StringComparison.Ordinal);
            if (!acceptanceValid ||
                serverAccepted != acceptanceClaimsServerAccepted)
            {
                error = "The native True Flight response contained an unsupported server-acceptance state.";
                return false;
            }

            status = new TrueFlightNativeStatus(
                enabled,
                restoring,
                restoreConfirmed,
                networkBackendReady,
                networkSessionDetected,
                networkTransportObserved,
                serverReplyObserved,
                serverAccepted,
                serverAcceptance,
                onlineVerified,
                authorityConfirmation,
                replicationRoute,
                networkPayloadSchemaValid,
                exactFlyingInputSubmitted,
                outboundFlyingServerFrame,
                authoritativeFlyingServerFrame,
                authoritativeConfirmationFresh);
            return true;
        }
        catch (JsonException ex)
        {
            error = "The native True Flight response was malformed: " + ex.Message;
            return false;
        }
    }

    public static bool TryReadEnabled(BridgeReply reply, out bool enabled, out string error)
    {
        var parsed = TryReadStatus(reply, out var status, out error);
        enabled = parsed && status.Enabled;
        return parsed;
    }

    public static bool TryReadShutdownRestored(BridgeReply reply, out bool restored, out string error)
    {
        if (!TryReadShutdownRestoration(reply, out restored, out error))
            return false;
        if (!reply.Success)
        {
            error = string.IsNullOrWhiteSpace(reply.Message)
                ? "The native bridge shutdown failed."
                : reply.Message;
            return false;
        }
        if (!restored)
        {
            error = "Native shutdown did not confirm True Flight restoration.";
            return false;
        }
        return true;
    }

    public static bool TryReadShutdownRestoration(
        BridgeReply reply,
        out bool restored,
        out string error)
    {
        restored = false;
        error = "";
        if (!reply.Ok)
        {
            error = string.IsNullOrWhiteSpace(reply.Message)
                ? "The native bridge shutdown transport failed."
                : reply.Message;
            return false;
        }

        try
        {
            using var document = JsonDocument.Parse(reply.Raw);
            var root = document.RootElement;
            if (root.ValueKind != JsonValueKind.Object ||
                root.EnumerateObject().Count(property => property.NameEquals("metadata")) != 1 ||
                !root.TryGetProperty("metadata", out var metadata) ||
                metadata.ValueKind != JsonValueKind.Object ||
                metadata.EnumerateObject().Count(property => property.NameEquals("true_flight_restored")) != 1 ||
                !TryReadStrictBoolean(metadata, "true_flight_restored", out restored))
            {
                error = "The native shutdown response did not contain a strict metadata.true_flight_restored boolean.";
                return false;
            }
            return true;
        }
        catch (JsonException ex)
        {
            error = "The native shutdown response was malformed: " + ex.Message;
            return false;
        }
    }

    private static bool TryReadStrictBoolean(JsonElement metadata, string name, out bool value)
    {
        value = false;
        if (!metadata.TryGetProperty(name, out var field) ||
            field.ValueKind is not (JsonValueKind.True or JsonValueKind.False))
        {
            return false;
        }
        value = field.GetBoolean();
        return true;
    }

    private static bool TryReadStrictString(JsonElement metadata, string name, out string value)
    {
        value = "";
        if (!metadata.TryGetProperty(name, out var field) || field.ValueKind != JsonValueKind.String)
            return false;
        value = field.GetString()?.Trim() ?? "";
        return value.Length > 0;
    }

    private static bool TryReadStrictInt32(JsonElement metadata, string name, out int value)
    {
        value = 0;
        return metadata.TryGetProperty(name, out var field) &&
               field.ValueKind == JsonValueKind.Number &&
               field.TryGetInt32(out value);
    }
}

/// <summary>
/// A one-command TCP client. Every connection is authenticated with the direct bridge's
/// unguessable instance token before the existing paint protocol is sent.
/// </summary>
public sealed class BridgeClient
{
    private readonly BridgeEndpoint endpoint;
    private readonly int expectedProcessId;
    private readonly TimeSpan? timeout;

    public BridgeClient(BridgeEndpoint endpoint, int expectedProcessId, TimeSpan? timeout = null)
    {
        if (expectedProcessId <= 0)
            throw new ArgumentOutOfRangeException(nameof(expectedProcessId));
        this.endpoint = endpoint ?? throw new ArgumentNullException(nameof(endpoint));
        this.expectedProcessId = expectedProcessId;
        this.timeout = timeout;
    }

    public async Task<BridgeReply> RequestAsync(string jsonLine, CancellationToken cancellationToken = default, TimeSpan? timeoutOverride = null)
    {
        try
        {
            using var timeoutCts = CreateTimeoutToken(cancellationToken, timeoutOverride ?? timeout);
            var token = timeoutCts?.Token ?? cancellationToken;
            using var client = new TcpClient();
            await client.ConnectAsync(endpoint.Host, endpoint.Port, token);
            await using var stream = client.GetStream();
            using var reader = new StreamReader(stream, Encoding.UTF8, leaveOpen: true);

            await WriteLineAsync(stream, BridgeProtocolV1.CreateHello(endpoint), token);
            var helloRaw = await reader.ReadLineAsync(token);
            if (string.IsNullOrWhiteSpace(helloRaw))
                return new BridgeReply(false, false, "hello_error", "Bridge returned no bootstrap response.", "");
            if (!BridgeProtocolV1.TryValidateHelloReply(helloRaw, endpoint, expectedProcessId, out var identity, out var helloError))
                return new BridgeReply(false, false, "hello_error", helloError, helloRaw);

            await WriteLineAsync(stream, jsonLine, token);
            var response = await reader.ReadToEndAsync(token);
            return Parse(response, identity);
        }
        catch (OperationCanceledException) when (!cancellationToken.IsCancellationRequested)
        {
            return new BridgeReply(false, false, "transport_error", "Bridge request timed out.", "");
        }
        catch (OperationCanceledException)
        {
            return new BridgeReply(false, false, "transport_error", "Bridge request canceled.", "");
        }
        catch (Exception ex)
        {
            return new BridgeReply(false, false, "transport_error", ex.Message, "");
        }
    }

    public Task<BridgeReply> PingAsync(CancellationToken cancellationToken = default, TimeSpan? timeoutOverride = null) =>
        RequestAsync("{\"type\":\"ping\"}", cancellationToken, timeoutOverride ?? TimeSpan.FromSeconds(2.5));

    public Task<BridgeReply> CancelPaintAsync(CancellationToken cancellationToken = default) =>
        RequestAsync("{\"type\":\"cancel_paint\"}", cancellationToken, TimeSpan.FromSeconds(5));

    public Task<BridgeReply> ShutdownAsync(
        CancellationToken cancellationToken = default,
        TimeSpan? timeoutOverride = null) =>
        RequestAsync("{\"type\":\"shutdown\"}", cancellationToken, timeoutOverride ?? TimeSpan.FromSeconds(15));

    public Task<BridgeReply> SetTrueFlightAsync(
        bool enabled,
        CancellationToken cancellationToken = default,
        TimeSpan? timeoutOverride = null) =>
        RequestAsync(
            JsonSerializer.Serialize(new { type = "true_flight_set", enabled }),
            cancellationToken,
            timeoutOverride ?? TimeSpan.FromSeconds(3));

    public Task<BridgeReply> GetTrueFlightStatusAsync(
        CancellationToken cancellationToken = default,
        TimeSpan? timeoutOverride = null) =>
        RequestAsync(
            "{\"type\":\"true_flight_status\"}",
            cancellationToken,
            timeoutOverride ?? TimeSpan.FromSeconds(1));

    public Task<BridgeReply> SendTrueFlightHeartbeatAsync(
        CancellationToken cancellationToken = default) =>
        RequestAsync(
            "{\"type\":\"true_flight_heartbeat\"}",
            cancellationToken,
            TimeSpan.FromMilliseconds(700));

    private static async Task WriteLineAsync(NetworkStream stream, string line, CancellationToken cancellationToken)
    {
        var value = line.EndsWith('\n') ? line : line + "\n";
        var bytes = Encoding.UTF8.GetBytes(value);
        await stream.WriteAsync(bytes, cancellationToken);
        await stream.FlushAsync(cancellationToken);
    }

    private static CancellationTokenSource? CreateTimeoutToken(CancellationToken cancellationToken, TimeSpan? timeout)
    {
        if (timeout is null || timeout.Value <= TimeSpan.Zero)
            return null;
        var cts = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        cts.CancelAfter(timeout.Value);
        return cts;
    }

    private static BridgeReply Parse(string raw, BridgeHelloIdentity identity)
    {
        if (string.IsNullOrWhiteSpace(raw))
            return new BridgeReply(false, false, "empty_response", "Bridge returned no response.", raw, identity.ProcessId, identity.InstanceId, identity.BridgeHash, identity.ProtocolVersion);
        try
        {
            using var doc = JsonDocument.Parse(raw);
            var root = doc.RootElement;
            var success = root.TryGetProperty("success", out var successProp) && successProp.GetBoolean();
            var stage = root.TryGetProperty("stage", out var stageProp) ? stageProp.GetString() ?? "" : "";
            var message = root.TryGetProperty("message", out var messageProp) ? messageProp.GetString() ?? "" : "";
            var processId = identity.ProcessId;
            if (root.TryGetProperty("metadata", out var metadata) &&
                metadata.ValueKind == JsonValueKind.Object &&
                metadata.TryGetProperty("pid", out var pidProp) &&
                pidProp.TryGetInt32(out var responsePid) &&
                responsePid != identity.ProcessId)
            {
                return new BridgeReply(false, false, "identity_error", "Bridge response PID did not match its authenticated hello.", raw, identity.ProcessId, identity.InstanceId, identity.BridgeHash, identity.ProtocolVersion);
            }
            return new BridgeReply(true, success, stage, message, raw, processId, identity.InstanceId, identity.BridgeHash, identity.ProtocolVersion);
        }
        catch (Exception ex)
        {
            return new BridgeReply(false, false, "parse_error", ex.Message, raw, identity.ProcessId, identity.InstanceId, identity.BridgeHash, identity.ProtocolVersion);
        }
    }
}
