using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Windows.Forms;

internal static class MonitorCheck {
    static void Check(bool valid,string message) {
        if (!valid) throw new InvalidOperationException(message);
    }
    static void Request(Process simulator,int value,string expected) {
        simulator.StandardInput.WriteLine(value);
        simulator.StandardInput.Flush();
        var reply = simulator.StandardOutput.ReadLineAsync();
        Check(reply.Wait(3000) && reply.Result==expected,"Monitor writer: "+expected);
    }
    static MonitorSample Read(MonitorChannel channel) {
        MonitorSample sample;
        Check(channel.Read(out sample),"Monitor frame missing");
        return sample;
    }

    [STAThread]
    static int Main(string[] args) {
        try {
            if (args.Length<1) return 2;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            using(var channel = new MonitorChannel())
            using(var worker = Process.Start(new ProcessStartInfo(args[0],channel.Token) {
                UseShellExecute=false, CreateNoWindow=true, RedirectStandardInput=true, RedirectStandardOutput=true
            })) {
                try {
                    Request(worker,0,"idle");
                    channel.Subscribe(true);
                    Request(worker,0,"sent");
                    var raw = Read(channel);
                    Check(raw.Operation==0 && raw.Has(MonitorFlags.Left) && raw.Has(MonitorFlags.Axis) &&
                        !raw.Has(MonitorFlags.Editing) && raw.X>.8f && raw.Language==1,"Physical-only standby state");
                    Check(raw.Neutral==.30f && raw.Direction==.70f &&
                          raw.Dominance==.15f && raw.RepeatMinimum==.55f,"Thresholds");
                    for(int i=1;i<=9;++i) {
                        Request(worker,i,"sent");
                        var current = Read(channel);
                        Check(current.Operation==i,"Recognized operation "+i);
                        if (i==7) Check(current.Has(MonitorFlags.Pressed) && current.Hold==650 &&
                                         current.Y==0 && current.Language==2 && current.Output==2,"Hold and OSC state");
                        else Check(current.Has(MonitorFlags.Editing) && !current.Has(MonitorFlags.Left),"Right-hand edit state");
                    }
                    Request(worker,10,"sent");
                    var neutral = Read(channel);
                    Check(neutral.X==0 && neutral.Y==0 && neutral.Has(MonitorFlags.Armed),"Neutral re-arms direction");
                    Request(worker,11,"sent");
                    var dashboard = Read(channel);
                    Check(dashboard.Has(MonitorFlags.Dashboard) && !dashboard.Has(MonitorFlags.Editing),"Dashboard pause");
                    Request(worker,12,"sent");
                    var unavailable = Read(channel);
                    Check(!unavailable.Has(MonitorFlags.Axis) && !unavailable.Has(MonitorFlags.Button),"Unavailable controller");
                    channel.Subscribe(false);
                    using(var window = new InputMonitor()) {
                        window.ShowInTaskbar=false;
                        window.StartPosition=FormStartPosition.Manual;
                        window.Location=new Point(-20000,-20000);
                        var manager=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"OSDey-Manager.exe");
                        window.Icon=Icon.ExtractAssociatedIcon(manager);
                        window.Show();
                        window.Connect(channel);
                        Request(worker,8,"sent");
                        window.RefreshSnapshot();
                        Check(window.Connected,"Open window follows Worker");
                        window.ToggleTopmost();
                        Check(window.TopMost,"Topmost on");
                        window.ToggleTopmost();
                        Check(!window.TopMost,"Topmost off");
                        var normal = window.Size;
                        window.Size=window.MinimumSize;
                        Application.DoEvents();
                        foreach(Control control in window.Controls)
                            Check(window.ClientRectangle.Contains(control.Bounds),"Small window clips control");
                        window.Size=normal;
                        Application.DoEvents();
                        if (args.Length>1) {
                            Request(worker,8,"sent");
                            window.RefreshSnapshot();
                            using(var bmp=new Bitmap(window.Width,window.Height)) {
                                window.DrawToBitmap(bmp,new Rectangle(Point.Empty,window.Size));
                                bmp.Save(args[1],System.Drawing.Imaging.ImageFormat.Png);
                            }
                        }
                        // A closed or hung worker cannot leave stale input visible.
                        Thread.Sleep(820);
                        window.RefreshSnapshot();
                        Check(!window.Connected,"Stale snapshot cleared");
                        window.Close();
                    }
                    Request(worker,0,"idle");
                    using(var reopened = new InputMonitor()) {
                        reopened.Connect(channel);
                        Request(worker,0,"sent");
                        reopened.RefreshSnapshot();
                        Check(reopened.Connected,"Reopen without starting a worker");
                        worker.StandardInput.Close();
                        Check(worker.WaitForExit(3000),"Worker shutdown");
                        reopened.Connect(null);
                        Check(!reopened.Connected,"Disconnect clears input");
                    }
                } finally {
                    if (!worker.HasExited) {
                        worker.StandardInput.Close();
                        if (!worker.WaitForExit(3000)) worker.Kill();
                    }
                }
            }
            return 0;
        } catch(Exception ex) {
            Console.Error.WriteLine(ex);
            return 1;
        }
    }
}
