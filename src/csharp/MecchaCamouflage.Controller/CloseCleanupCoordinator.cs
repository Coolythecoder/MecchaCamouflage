namespace MecchaCamouflage.Controller;

public sealed record CloseCleanupResult(
    bool ShutdownAttempted,
    bool ShutdownSucceeded,
    bool RestorationConfirmed,
    string DrainFailure,
    string ShutdownMessage);

/// <summary>
/// Runs close cleanup in independent bounded phases. A canceled or failed warmup drain is
/// diagnostic only: it must never consume the shutdown phase's cancellation budget.
/// </summary>
public static class CloseCleanupCoordinator
{
    public static async Task<CloseCleanupResult> RunAsync(
        Func<CancellationToken, Task> drainWarmup,
        Func<CancellationToken, Task<HostCommandResult>> shutdownBridge,
        TimeSpan drainTimeout,
        TimeSpan shutdownTimeout)
    {
        ArgumentNullException.ThrowIfNull(drainWarmup);
        ArgumentNullException.ThrowIfNull(shutdownBridge);
        if (drainTimeout <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException(nameof(drainTimeout));
        if (shutdownTimeout <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException(nameof(shutdownTimeout));

        var drainFailure = "";
        using (var drainCancellation = new CancellationTokenSource(drainTimeout))
        {
            try
            {
                await drainWarmup(drainCancellation.Token).ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
                drainFailure = "Bridge warmup drain timed out.";
            }
            catch (Exception ex)
            {
                drainFailure = "Bridge warmup drain failed: " + ex.Message;
            }
        }

        using var shutdownCancellation = new CancellationTokenSource(shutdownTimeout);
        try
        {
            var result = await shutdownBridge(shutdownCancellation.Token).ConfigureAwait(false);
            return new CloseCleanupResult(
                ShutdownAttempted: true,
                ShutdownSucceeded: result.Success,
                RestorationConfirmed: result.RestorationConfirmed ?? result.Success,
                DrainFailure: drainFailure,
                ShutdownMessage: result.Message);
        }
        catch (OperationCanceledException)
        {
            return new CloseCleanupResult(
                ShutdownAttempted: true,
                ShutdownSucceeded: false,
                RestorationConfirmed: false,
                DrainFailure: drainFailure,
                ShutdownMessage: "Bridge shutdown and restoration confirmation timed out.");
        }
        catch (Exception ex)
        {
            return new CloseCleanupResult(
                ShutdownAttempted: true,
                ShutdownSucceeded: false,
                RestorationConfirmed: false,
                DrainFailure: drainFailure,
                ShutdownMessage: "Bridge shutdown failed: " + ex.Message);
        }
    }
}
