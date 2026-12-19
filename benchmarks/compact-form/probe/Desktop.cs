using System.ComponentModel;
using System.Runtime.InteropServices;

static class Desktop {
    [StructLayout(LayoutKind.Sequential)]
    internal struct Point { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32")] internal static extern bool SetProcessDpiAwarenessContext(nint context);
    [DllImport("user32", CharSet=CharSet.Unicode)] internal static extern nint FindWindow(string? cls, string title);
    [DllImport("user32")] internal static extern uint GetWindowThreadProcessId(nint hwnd, out int pid);
    [DllImport("user32")] internal static extern bool IsWindowVisible(nint hwnd);
    [DllImport("user32")] internal static extern bool GetClientRect(nint hwnd, out Rect rect);
    [DllImport("user32")] internal static extern bool ClientToScreen(nint hwnd, ref Point pt);
    [DllImport("user32")] internal static extern uint GetDpiForWindow(nint hwnd);
    [DllImport("user32")] internal static extern nint GetDC(nint hwnd);
    [DllImport("user32")] internal static extern int ReleaseDC(nint hwnd, nint dc);
    [DllImport("user32")] internal static extern bool SetWindowPos(nint hwnd, nint after,
        int x, int y, int cx, int cy, uint flags);
    [DllImport("user32")] internal static extern nint WindowFromPoint(Point point);
    [DllImport("user32")] internal static extern nint GetAncestor(nint hwnd, uint flags);
    [DllImport("user32")] internal static extern bool PostMessage(nint hwnd, uint msg, nint w, nint l);
    [DllImport("gdi32")] internal static extern nint CreateCompatibleDC(nint source);
    [DllImport("gdi32")] internal static extern nint SelectObject(nint dc, nint obj);
    [DllImport("gdi32")] internal static extern bool DeleteDC(nint dc);
    [DllImport("gdi32")] internal static extern bool DeleteObject(nint obj);
    [StructLayout(LayoutKind.Sequential)]
    internal struct BitmapInfo {
        public uint Size; public int Width, Height; public ushort Planes, Bits;
        public uint Compression, ImageSize; public int XPels, YPels; public uint Used, Important;
    }
    [DllImport("gdi32")] internal static extern nint CreateDIBSection(nint dc, ref BitmapInfo info,
        uint usage, out nint bits, nint section, uint offset);
    [DllImport("gdi32")] internal static extern bool StretchBlt(nint dest, int x, int y, int w,
        int h, nint src, int sx, int sy, int sw, int sh, uint rop);
    [DllImport("gdi32")] internal static extern bool GdiFlush();
    [DllImport("winmm")] internal static extern uint timeBeginPeriod(uint period);
    [DllImport("winmm")] internal static extern uint timeEndPeriod(uint period);
}

sealed class ClientSample : IDisposable {
    const int Width = 224, Height = 133;
    readonly nint screen, memory, bitmap, previous, bits;
    public ClientSample() {
        screen = Desktop.GetDC(0);
        memory = Desktop.CreateCompatibleDC(screen);
        var info = new Desktop.BitmapInfo { Size = 40, Width = Width, Height = -Height, Planes = 1, Bits = 32 };
        bitmap = Desktop.CreateDIBSection(screen, ref info, 0, out bits, 0, 0);
        previous = Desktop.SelectObject(memory, bitmap);
        if (bits == 0 || screen == 0 || memory == 0) {
            Dispose();
            throw new Win32Exception();
        }
    }

    public unsafe (ulong Hash, bool Drawn) Read(nint hwnd) {
        Desktop.GetClientRect(hwnd, out var rect);
        var origin = new Desktop.Point();
        Desktop.ClientToScreen(hwnd, ref origin);
        // Sample the form only, excluding the native frame and blank bottom margin.
        int x = origin.X + rect.Right / 80, y = origin.Y + rect.Bottom / 60;
        if (!Desktop.StretchBlt(memory, 0, 0, Width, Height, screen, x, y,
            rect.Right * 14 / 15, rect.Bottom * 53 / 62, 0x00CC0020)) throw new Win32Exception();
        Desktop.GdiFlush();
        uint* pixels = (uint*)bits;
        uint bg = pixels[0] & 0xffffff;
        ulong hash = 14695981039346656037UL;
        int bands = 0;
        bool preceding = false;
        for (int row = 0; row < Height; row++) {
            int changed = 0;
            for (int col = 0; col < Width; col++) {
                uint rgb = pixels[row * Width + col] & 0xffffff;
                if (rgb != bg) changed++;
                hash = (hash ^ rgb) * 1099511628211UL;
            }
            bool occupied = changed > Width / 3;
            if (occupied && !preceding) bands++;
            preceding = occupied;
        }
        return (hash, bands >= 6);
    }

    public void Dispose() {
        if (previous != 0) Desktop.SelectObject(memory, previous);
        if (bitmap != 0) Desktop.DeleteObject(bitmap);
        if (memory != 0) Desktop.DeleteDC(memory);
        if (screen != 0) Desktop.ReleaseDC(0, screen);
    }
}
