using System.Runtime.InteropServices;

namespace GranUI;

[StructLayout(LayoutKind.Sequential)]
public readonly record struct CodeToken(nuint Begin, nuint End, float R, float G, float B, float A);

[StructLayout(LayoutKind.Sequential)]
public readonly record struct CodeFold(nuint FirstLine, nuint LastLine);

public sealed partial class Application
{
    [DllImport("gran_c", CallingConvention = CallingConvention.Cdecl)]
    static extern int gran_code_editor_snapshot(IntPtr app, [MarshalAs(UnmanagedType.LPUTF8Str)] string target,
        out ulong version, out IntPtr text);

    [DllImport("gran_c", CallingConvention = CallingConvention.Cdecl)]
    static extern int gran_code_editor_set_tokens(IntPtr app, [MarshalAs(UnmanagedType.LPUTF8Str)] string target,
        ulong version, IntPtr tokens, nuint count, out int applied);

    public (string Text, ulong Version) CodeSnapshot(string target)
    {
        Check(gran_code_editor_snapshot(Handle, Arguments.Text(target), out var version, out var text));
        return (OwnedString(text), version);
    }

    [DllImport("gran_c", CallingConvention = CallingConvention.Cdecl)]
    static extern int gran_code_editor_set_folds(IntPtr app, [MarshalAs(UnmanagedType.LPUTF8Str)] string target,
        ulong version, IntPtr ranges, nuint count, out int applied);

    public bool SetCodeFolds(string target, ulong version, IReadOnlyList<CodeFold> ranges)
    {
        using var args = new Arguments();
        var values = ranges.ToArray();
        Check(gran_code_editor_set_folds(Handle, Arguments.Text(target), version,
            args.Array(values), (nuint)values.Length, out var applied));
        return applied != 0;
    }

    public bool SetCodeTokens(string target, ulong version, IReadOnlyList<CodeToken> tokens)
    {
        using var args = new Arguments();
        var values = tokens.ToArray();
        Check(gran_code_editor_set_tokens(Handle, Arguments.Text(target), version,
            args.Array(values), (nuint)values.Length, out var applied));
        return applied != 0;
    }
}
