using System.Diagnostics;
using System.Text.Json;

static class Program {
    static (nint Hwnd, int Width, int Height, uint Dpi) Locate(string title, Process process, Stopwatch time) {
        while (time.Elapsed.TotalSeconds < 25 && !process.HasExited) {
            nint hwnd = Desktop.FindWindow(null, title);
            Desktop.GetWindowThreadProcessId(hwnd, out int owner);
            if (owner == process.Id && Desktop.IsWindowVisible(hwnd)) {
                Desktop.SetWindowPos(hwnd, -1, 20, 20, 0, 0, 0x0011);
                Desktop.GetClientRect(hwnd, out var rect);
                uint dpi = Desktop.GetDpiForWindow(hwnd);
                if (Math.Abs(rect.Right * 96d / dpi - 960) <= 2 &&
                    Math.Abs(rect.Bottom * 96d / dpi - 620) <= 2)
                    return (hwnd, rect.Right, rect.Bottom, dpi);
            }
            Thread.Sleep(3);
        }
        throw new Exception($"No visible 960×620 client for '{title}', process exited={process.HasExited}");
    }

    static double Quantile(List<double> values, double q) {
        values.Sort();
        return values[(int)Math.Ceiling(values.Count * q) - 1];
    }

    static object Measure(string exe, string title, ClientSample sample) {
        if (Desktop.FindWindow(null, title) != 0) throw new Exception("Benchmark window already open");
        var info = new ProcessStartInfo(exe) { WorkingDirectory = Path.GetDirectoryName(exe)!, UseShellExecute = false };
        var clock = Stopwatch.StartNew();
        using var process = Process.Start(info) ?? throw new Exception("Process.Start failed");
        nint hwnd = 0;
        try {
            var window = Locate(title, process, clock);
            hwnd = window.Hwnd;
            double startup;
            while (true) {
                if (sample.Read(hwnd).Drawn) { startup = clock.Elapsed.TotalMilliseconds; break; }
                if (clock.Elapsed.TotalSeconds > 25) throw new Exception("Form pixels did not appear");
                Thread.Sleep(2);
            }
            Thread.Sleep(1500);
            var memory = ProcessTree.Memory(process.Id);
            var intervals = new List<double>();
            double previous = -1, lastPoll = clock.Elapsed.TotalMilliseconds, worstPoll = 0;
            double end = lastPoll + 6500;
            ulong lastHash = 0;
            while (clock.Elapsed.TotalMilliseconds < end) {
                var center = new Desktop.Point { X = window.Width / 2, Y = window.Height / 2 };
                Desktop.ClientToScreen(hwnd, ref center);
                if (Desktop.GetAncestor(Desktop.WindowFromPoint(center), 2) != hwnd)
                    throw new Exception("Benchmark client occluded");
                var current = sample.Read(hwnd);
                double now = clock.Elapsed.TotalMilliseconds;
                if (!current.Drawn) throw new Exception("Form lost during measurement");
                worstPoll = Math.Max(worstPoll, now - lastPoll);
                lastPoll = now;
                if (current.Hash != lastHash) {
                    if (previous >= 0) intervals.Add(now - previous);
                    previous = now; lastHash = current.Hash;
                }
                Thread.Sleep(2);
            }
            if (intervals.Count < 10) throw new Exception($"Only {intervals.Count} changes detected");
            return new { startupMs = startup, privateBytes = memory.Private, workingSetBytes = memory.Working,
                processes = memory.Processes, frameMs = Quantile(intervals, 0.50),
                frameP95Ms = Quantile(intervals, 0.95), visibleChanges = intervals.Count, maxPollMs = worstPoll,
                clientWidth = window.Width, clientHeight = window.Height, dpi = window.Dpi };
        } finally {
            if (hwnd != 0 && !process.HasExited) Desktop.PostMessage(hwnd, 0x10, 0, 0);
            if (!process.WaitForExit(4000)) { process.Kill(entireProcessTree:true); process.WaitForExit(); }
        }
    }

    static int Main(string[] args) {
        if (args.Length != 2) { Console.Error.WriteLine("Probe <exe> <window-title>"); return 2; }
        Desktop.SetProcessDpiAwarenessContext(-4);
        Desktop.timeBeginPeriod(1);
        try {
            using var sample = new ClientSample();
            Console.WriteLine(JsonSerializer.Serialize(Measure(Path.GetFullPath(args[0]), args[1], sample)));
            return 0;
        } catch (Exception error) {
            Console.Error.WriteLine(error.Message);
            return 1;
        } finally { Desktop.timeEndPeriod(1); }
    }
}
