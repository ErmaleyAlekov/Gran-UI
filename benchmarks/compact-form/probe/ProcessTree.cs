using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

static class ProcessTree {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct Entry {
        public uint Size, Usage, Id; public nuint Heap;
        public uint Module, Threads, Parent; public int Priority; public uint Flags;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst=260)] public string Name;
    }
    [DllImport("kernel32", SetLastError=true)]
    static extern nint CreateToolhelp32Snapshot(uint flags, uint pid);
    [DllImport("kernel32", CharSet=CharSet.Unicode)] static extern bool Process32First(nint snapshot, ref Entry entry);
    [DllImport("kernel32", CharSet=CharSet.Unicode)] static extern bool Process32Next(nint snapshot, ref Entry entry);
    [DllImport("kernel32")] static extern bool CloseHandle(nint handle);

    public static (long Private, long Working, int Processes) Memory(int root) {
        nint snapshot = CreateToolhelp32Snapshot(2, 0);
        if (snapshot == -1) throw new Win32Exception();
        var children = new Dictionary<int, List<int>>();
        try {
            var entry = new Entry { Size = (uint)Marshal.SizeOf<Entry>() };
            if (!Process32First(snapshot, ref entry)) throw new Win32Exception();
            do {
                int parent = (int)entry.Parent;
                if (!children.ContainsKey(parent)) children[parent] = new();
                children[parent].Add((int)entry.Id);
            } while (Process32Next(snapshot, ref entry));
        } finally { CloseHandle(snapshot); }
        var queue = new Queue<int>();
        queue.Enqueue(root);
        long committed = 0, working = 0;
        int count = 0;
        while (queue.TryDequeue(out int id)) {
            using var process = Process.GetProcessById(id);
            committed += process.PrivateMemorySize64;
            working += process.WorkingSet64;
            count++;
            if (children.TryGetValue(id, out var list)) foreach (int child in list) queue.Enqueue(child);
        }
        return (committed, working, count);
    }
}
