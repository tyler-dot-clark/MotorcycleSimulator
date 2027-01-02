// One foreground handoff to the launched game. Never follow it through loading or gameplay.
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

internal sealed class StartupFocus : IDisposable
{
    const uint ForegroundEvent = 3, WaitTimeout = 258, Infinite = 0xffffffff;
    const int ShowWithoutActivation = 4, Owner = 4, ExStyle = -20, ToolWindow = 0x80;
    readonly IntPtr origin;
    readonly ForegroundChanged changed;
    IntPtr hook;
    bool cancelled;
    uint gamePid;
    bool gameAnnounced;

    // An out-of-context notification catches changes even while CreateProcess is busy.
    // Only the original foreground handle is compared. No input or window titles are recorded.
    internal StartupFocus(bool enabled)
    {
        origin = enabled ? GetForegroundWindow() : IntPtr.Zero;
        if (origin == IntPtr.Zero) { Cancel(); return; }
        changed = OnForeground;
        hook = SetWinEventHook(ForegroundEvent, ForegroundEvent, IntPtr.Zero, changed, 0, 0, 0);
        if (hook == IntPtr.Zero || GetForegroundWindow() != origin) Cancel();
    }

    void OnForeground(IntPtr h, uint kind, IntPtr window, int obj, int child, uint thread, uint time)
    {
        if (cancelled) return;
        // A passive first ShowWindow can announce the child even when Windows
        // keeps the launching app in front. Only allow that initial transition.
        // Returning to the origin after the game appeared is a switch away too.
        if (window == origin && !gameAnnounced) return;
        if (!gameAnnounced && gamePid != 0 && GameWindow(window, gamePid))
        {
            gameAnnounced = true;
            return;
        }
        Cancel();
    }

    internal void Cancel() { cancelled = true; }

    public void Dispose()
    {
        Cancel();
        if (hook != IntPtr.Zero)
        {
            UnhookWinEvent(hook);
            hook = IntPtr.Zero;
        }
        GC.KeepAlive(changed);
    }

    bool StillLaunching()
    {
        if (cancelled) return false;
        Application.DoEvents(); // Dispatch foreground notifications on the installing STA.
        if (GetForegroundWindow() != origin) Cancel();
        return !cancelled;
    }

    static bool GameWindow(IntPtr window, uint pid)
    {
        uint owner;
        GetWindowThreadProcessId(window, out owner);
        if (owner != pid || !IsWindowVisible(window) || GetWindow(window, Owner) != IntPtr.Zero ||
            (GetWindowLongW(window, ExStyle) & ToolWindow) != 0) return false;
        var name = new StringBuilder(64);
        return GetClassNameW(window, name, name.Capacity) > 0 && name.ToString() == "UnrealWindow";
    }

    // True means keep waiting for the first visible, unowned game window.
    internal bool WaitingForWindow(uint pid)
    {
        if (!StillLaunching()) return false;
        IntPtr target = IntPtr.Zero;
        EnumWindows(delegate(IntPtr window, IntPtr unused) {
            if (!GameWindow(window, pid)) return true;
            target = window;
            return false;
        }, IntPtr.Zero);
        if (target == IntPtr.Zero) return true;

        // Don't race an Alt-Tab in progress, activate a replacement HWND or retry a refusal.
        bool mayActivate = StillLaunching() && GetAsyncKeyState(0x12) >= 0 && GameWindow(target, pid);
        Cancel();
        if (!mayActivate) return false;
        if (IsIconic(target)) ShowWindowAsync(target, ShowWithoutActivation);
        if (GetForegroundWindow() == origin) SetForegroundWindow(target);
        return false;
    }

    internal int Run(string exe, string flags, string directory)
    {
        // Ask Windows to show the child passively on first display. This keeps even a
        // switch made before Unreal creates a window under the player's control.
        var start = new StartupInfo();
        start.size = Marshal.SizeOf(typeof(StartupInfo));
        start.flags = 1; // STARTF_USESHOWWINDOW
        start.show = ShowWithoutActivation;
        ProcessInfo game;
        var command = new StringBuilder("\"" + exe + "\" " + flags);
        if (!CreateProcessW(exe, command, IntPtr.Zero, IntPtr.Zero, false, 0,
                            IntPtr.Zero, directory, ref start, out game))
            throw new Win32Exception(Marshal.GetLastWin32Error());
        CloseHandle(game.thread);
        try
        {
            try
            {
                gamePid = game.pid;
                var elapsed = Stopwatch.StartNew();
                while (elapsed.ElapsedMilliseconds < 120000 && WaitingForWindow(game.pid) &&
                       WaitForSingleObject(game.process, 50) == WaitTimeout) {}
            }
            finally { Dispose(); }
            // Preserve the single-ride mutex for the complete game lifetime.
            uint code;
            if (WaitForSingleObject(game.process, Infinite) != 0 || !GetExitCodeProcess(game.process, out code))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            return unchecked((int)code);
        }
        finally { CloseHandle(game.process); }
    }

    [StructLayout(LayoutKind.Sequential)]
    struct StartupInfo
    {
        public int size;
        public IntPtr reserved, desktop, title;
        public uint x, y, width, height, charsX, charsY, fill, flags;
        public ushort show, reservedSize;
        public IntPtr reservedData, input, output, error;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct ProcessInfo { public IntPtr process, thread; public uint pid, tid; }

    delegate void ForegroundChanged(IntPtr h, uint kind, IntPtr window, int obj, int child, uint thread, uint time);
    delegate bool WindowCallback(IntPtr window, IntPtr param);
    [DllImport("user32.dll")] static extern IntPtr SetWinEventHook(uint min, uint max, IntPtr module, ForegroundChanged fn, uint pid, uint tid, uint flags);
    [DllImport("user32.dll")] static extern bool UnhookWinEvent(IntPtr hook);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr window);
    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr window);
    [DllImport("user32.dll")] static extern bool ShowWindowAsync(IntPtr window, int cmd);
    [DllImport("user32.dll")] static extern short GetAsyncKeyState(int key);
    [DllImport("user32.dll")] static extern bool EnumWindows(WindowCallback callback, IntPtr param);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr window, int cmd);
    [DllImport("user32.dll", ExactSpelling=true)] static extern int GetWindowLongW(IntPtr window, int index);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)] static extern int GetClassNameW(IntPtr window, StringBuilder name, int count);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, ExactSpelling=true, SetLastError=true)]
    static extern bool CreateProcessW(string exe, StringBuilder command, IntPtr processAttributes,
        IntPtr threadAttributes, bool inherit, uint flags, IntPtr environment, string directory,
        ref StartupInfo start, out ProcessInfo process);
    [DllImport("kernel32.dll", SetLastError=true)] static extern uint WaitForSingleObject(IntPtr handle, uint ms);
    [DllImport("kernel32.dll", SetLastError=true)] static extern bool GetExitCodeProcess(IntPtr process, out uint code);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
}
