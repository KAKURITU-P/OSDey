using Microsoft.Win32;
using System;
using System.Diagnostics;
using System.Threading;
using System.Windows.Forms;

internal static class Startup {
    const string RunKey = @"Software\Microsoft\Windows\CurrentVersion\Run";
    const string ValueName = "OSDey.VRChat";
    const string WatcherLock = @"Local\OSDey_VRChat_Watcher";

    static string WatchCommand {
        get { return "\"" + Application.ExecutablePath + "\" --watch-vrchat"; }
    }

    public static bool Enabled() {
        using (var key = Registry.CurrentUser.OpenSubKey(RunKey)) {
            return key != null && String.Equals(key.GetValue(ValueName) as string,
                WatchCommand,StringComparison.OrdinalIgnoreCase);
        }
    }

    public static void Set(bool enabled) {
        if (!enabled) {
            using (var key = Registry.CurrentUser.OpenSubKey(RunKey,true))
                if (key != null && Enabled()) key.DeleteValue(ValueName,false);
            return;
        }
        using (var key = Registry.CurrentUser.CreateSubKey(RunKey))
            key.SetValue(ValueName,WatchCommand,RegistryValueKind.String);
        try {
            Launch("--watch-vrchat");
        } catch {
            Set(false);
            throw;
        }
    }

    public static int Disable() {
        if (!Enabled()) return 0;
        Set(false);
        // Give the current watcher time to release its EXE before uninstall.
        Mutex watcher;
        if (Mutex.TryOpenExisting(WatcherLock,out watcher)) {
            using (watcher) {
                try {
                    if (watcher.WaitOne(4000)) watcher.ReleaseMutex();
                } catch (AbandonedMutexException) { watcher.ReleaseMutex(); }
            }
        }
        return 0;
    }

    static void Launch(string argument) {
        using (var child = Process.Start(new ProcessStartInfo(Application.ExecutablePath,argument) {
            UseShellExecute = false, CreateNoWindow = true
        })) { }
    }

    static bool InSession(string name,int session) {
        var processes = Process.GetProcessesByName(name);
        try {
            foreach (var process in processes) {
                try { if (process.SessionId == session) return true; }
                catch (InvalidOperationException) { }
                catch (System.ComponentModel.Win32Exception) { }
            }
            return false;
        } finally {
            foreach (var process in processes) process.Dispose();
        }
    }

    public static int Watch() {
        bool first;
        using (var instance = new Mutex(true,WatcherLock,out first)) {
            if (!first || !Enabled()) return 0;
            int session;
            using (var current = Process.GetCurrentProcess()) session = current.SessionId;
            bool startedForGame = false;
            using (var timer = new System.Windows.Forms.Timer {Interval = 1500}) {
                timer.Tick += delegate {
                    if (!Enabled()) { Application.ExitThread(); return; }
                    if (!InSession("VRChat",session)) startedForGame = false;
                    else if (!startedForGame && InSession("vrserver",session)) {
                        startedForGame = true;
                        try { Launch("--vrchat-start"); }
                        catch (System.ComponentModel.Win32Exception) { }
                    }
                };
                timer.Start();
                Application.Run();
            }
        }
        return 0;
    }
}
