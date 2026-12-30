param(
    [Parameter(Mandatory=$true)][string] $Monitor,
    [string] $Image = 'build\cmd-os.d71',
    [string] $Vice = 'D:\temp\GTK3VICE-3.9-win64\bin\x128.exe',
    [string[]] $ViceArguments = @(),
    [int] $TimeoutSeconds = 120
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
# GTK can show a hidden window again. Use a private desktop and never activate it.
if (-not ('CmdOsViceTest' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;

public static class CmdOsViceTest {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct Startup {
        public int size;
        public string reserved, desktop, title;
        public int x, y, w, h, cols, rows, fill, flags;
        public short show, bytes;
        public IntPtr data, input, output, error;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct Child { public IntPtr process, thread; public int pid, tid; }

    [DllImport("user32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr CreateDesktop(string name, IntPtr device, IntPtr mode,
        uint flags, uint access, IntPtr security);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr handle);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern bool CreateProcess(string exe, StringBuilder command, IntPtr psa,
        IntPtr tsa, bool inherit, uint flags, IntPtr env, string cwd,
        ref Startup startup, out Child child);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern uint WaitForSingleObject(IntPtr handle, uint timeout);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool GetExitCodeProcess(IntPtr handle, out uint code);
    [DllImport("kernel32.dll")] static extern bool TerminateProcess(IntPtr handle, uint code);

    public static uint Run(string exe, string command, string cwd, uint timeout) {
        Startup s = new Startup();
        s.size = Marshal.SizeOf(s);
        s.desktop = "CmdOsTest-" + Guid.NewGuid().ToString("N");
        s.flags = 1; // STARTF_USESHOWWINDOW, SW_HIDE
        IntPtr desk = CreateDesktop(s.desktop, IntPtr.Zero, IntPtr.Zero, 0,
                                    0x1ff, IntPtr.Zero);
        if (desk == IntPtr.Zero) throw new Win32Exception();
        try {
            Child c;
            if (!CreateProcess(exe, new StringBuilder(command), IntPtr.Zero, IntPtr.Zero,
                               false, 0x08000000, IntPtr.Zero, cwd, ref s, out c))
                throw new Win32Exception();
            CloseHandle(c.thread);
            try {
                uint wait = WaitForSingleObject(c.process, timeout);
                if (wait == 258) {
                    TerminateProcess(c.process, 1);
                    WaitForSingleObject(c.process, 5000);
                    throw new TimeoutException("VICE test timed out.");
                }
                uint code;
                if (wait != 0 || !GetExitCodeProcess(c.process, out code))
                    throw new Win32Exception();
                return code;
            } finally { CloseHandle(c.process); }
        } finally { CloseDesktop(desk); }
    }
}
'@
}

$log = 'build\{0}-test.log' -f [IO.Path]::GetFileNameWithoutExtension($Monitor)
$argv = @($Vice, '-default', '-80col', '-warp', '-sounddev', 'dummy',
          '-drive8type', '1571', '-8', $Image, '-moncommands', $Monitor,
          '-monlogname', $log, '-monlog', '-limitcycles', '180000000') + $ViceArguments
$command = ($argv | ForEach-Object {
    if ($_ -match '"') { throw 'Pass individual arguments without quotes.' }
    '"' + $_ + '"'
}) -join ' '
$code = [CmdOsViceTest]::Run($Vice, $command, $root, ($TimeoutSeconds * 1000))
if ($code) { throw "VICE exit code $code. Check $log." }
Write-Output (Join-Path $root $log)
