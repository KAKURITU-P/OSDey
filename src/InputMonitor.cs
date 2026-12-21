using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO.MemoryMappedFiles;
using System.Threading;
using System.Windows.Forms;

[Flags]
internal enum MonitorFlags {
    Left=1, Axis=2, Button=4, Pressed=8, Editing=16, Dashboard=32, Armed=64
}

internal struct MonitorSample {
    public MonitorFlags Flags;
    public float X, Y;
    public int Hold, Language, Output, Operation, EventTick;
    public float Neutral, Direction, Dominance, RepeatMinimum;

    public bool Has(MonitorFlags flag) { return (Flags & flag) != 0; }
}

internal sealed class MonitorChannel : IDisposable {
    // Same offsets as MonitorWriter in monitor.hpp. No payload contains text.
    const int Enabled = 0, Sequence = 4, Capacity = 56;
    readonly MemoryMappedFile map;
    readonly MemoryMappedViewAccessor view;
    int sequence;
    public readonly string Token = Guid.NewGuid().ToString("N");

    public MonitorChannel() {
        map = MemoryMappedFile.CreateNew(@"Local\OSDey.Input." + Token,Capacity);
        try { view = map.CreateViewAccessor(0,Capacity,MemoryMappedFileAccess.ReadWrite); }
        catch { map.Dispose(); throw; }
    }

    public void Subscribe(bool subscribe) {
        if (subscribe) sequence = view.ReadInt32(Sequence);
        view.Write(Enabled,subscribe ? 1 : 0);
    }

    public bool Read(out MonitorSample sample) {
        sample = new MonitorSample();
        int before = view.ReadInt32(Sequence);
        if (before == sequence || (before&1)!=0) return false;
        Thread.MemoryBarrier();
        var next = new MonitorSample {
            Flags=(MonitorFlags)view.ReadInt32(8), X=view.ReadSingle(12), Y=view.ReadSingle(16),
            Hold=view.ReadInt32(20), Language=view.ReadInt32(24), Output=view.ReadInt32(28),
            Operation=view.ReadInt32(32), EventTick=view.ReadInt32(36),
            Neutral=view.ReadSingle(40), Direction=view.ReadSingle(44),
            Dominance=view.ReadSingle(48), RepeatMinimum=view.ReadSingle(52)
        };
        Thread.MemoryBarrier();
        if (before != view.ReadInt32(Sequence)) return false;
        sequence = before;
        sample = next;
        return true;
    }

    public void Dispose() {
        view.Dispose();
        map.Dispose();
    }
}

internal sealed class InputMonitor : Form {
    readonly MonitorSurface surface = new MonitorSurface();
    readonly CheckBox topmost = new CheckBox {
        Text="最前面に表示", AutoSize=true, Margin=new Padding(0,5,0,0)
    };
    readonly System.Windows.Forms.Timer timer = new System.Windows.Forms.Timer {Interval=33};
    MonitorChannel channel;
    long lastUpdate;
    MonitorSample? newest;

    public InputMonitor() {
        Text = "OSDey Input Monitor";
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        Font = new Font("Yu Gothic UI",10);
        ClientSize = new Size(444,503);
        MinimumSize = new Size(285,355);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Color.FromArgb(245,246,246);
        var toolbar = new FlowLayoutPanel {
            Dock=DockStyle.Top, Height=32, FlowDirection=FlowDirection.RightToLeft,
            WrapContents=false, Padding=new Padding(0,0,16,0)
        };
        topmost.CheckedChanged += delegate { TopMost=topmost.Checked; };
        toolbar.Controls.Add(topmost);
        Controls.Add(surface);
        Controls.Add(toolbar);
        timer.Tick += delegate { RefreshSnapshot(); };
    }

    public void Connect(MonitorChannel next) {
        if (channel == next) return;
        timer.Stop();
        if (channel != null) channel.Subscribe(false);
        channel = next;
        newest = null;
        surface.ShowSample(null,0);
        if (channel != null) {
            channel.Subscribe(true);
            timer.Start();
        }
    }

    internal void RefreshSnapshot() {
        if (channel == null) return;
        long now = Stopwatch.GetTimestamp();
        MonitorSample sample;
        if (channel.Read(out sample)) {
            newest = sample;
            lastUpdate = now;
        } else if (newest.HasValue && now-lastUpdate > Stopwatch.Frequency*3/4) {
            newest = null;
        }
        int recent = 0;
        if (newest.HasValue && unchecked((uint)(Environment.TickCount-newest.Value.EventTick))<800)
            recent = newest.Value.Operation;
        surface.ShowSample(newest,recent);
    }

    internal bool Connected { get { return newest.HasValue; } }
    internal void ToggleTopmost() { topmost.Checked = !topmost.Checked; }

    protected override void Dispose(bool disposing) {
        if (disposing) {
            Connect(null);
            timer.Dispose();
        }
        base.Dispose(disposing);
    }
}

internal sealed class MonitorSurface : Control {
    static readonly Color Ink = Color.FromArgb(25,30,33);
    static readonly Color Muted = Color.FromArgb(83,91,95);
    static readonly Color Line = Color.FromArgb(162,170,174);
    static readonly Color Paper = Color.FromArgb(245,246,246);
    static readonly string[] OperationLabels = {
        "—","UP","DOWN","LEFT","RIGHT","TAP","DOUBLE CLICK","HOLD","REPEAT UP","REPEAT DOWN"
    };
    MonitorSample? sample;
    int operation;

    public MonitorSurface() {
        Dock = DockStyle.Fill;
        BackColor = Paper;
        DoubleBuffered = true;
        ResizeRedraw = true;
        AccessibleName = "OSDey スティック状態";
    }

    public void ShowSample(MonitorSample? data,int recognized) {
        if (sample.Equals(data) && operation==recognized) return;
        sample = data;
        operation = recognized;
        Invalidate();
    }

    protected override void OnPaint(PaintEventArgs e) {
        base.OnPaint(e);
        var g = e.Graphics;
        float scale = Math.Min(ClientSize.Width/420f,ClientSize.Height/446f);
        if (scale <= 0) return;
        g.TranslateTransform((ClientSize.Width-420*scale)/2,(ClientSize.Height-446*scale)/2);
        g.ScaleTransform(scale,scale);
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
        using (var text = new SolidBrush(Ink))
        using (var muted = new SolidBrush(Muted))
        using (var border = new Pen(Line,1.5f))
        using (var guide = new Pen(Line,1.1f) {DashStyle=DashStyle.Dash})
        using (var context = new Font("Yu Gothic UI",14,FontStyle.Regular,GraphicsUnit.Pixel))
        using (var direction = new Font("Yu Gothic UI",21,FontStyle.Bold,GraphicsUnit.Pixel))
        using (var result = new Font("Yu Gothic UI",31,FontStyle.Bold,GraphicsUnit.Pixel))
        using (var center = new StringFormat {Alignment=StringAlignment.Center, LineAlignment=StringAlignment.Center})
        using (var right = new StringFormat {Alignment=StringAlignment.Far}) {
            var data = sample.GetValueOrDefault();
            bool online = sample.HasValue;
            bool axis = online && data.Has(MonitorFlags.Axis);
            bool button = online && data.Has(MonitorFlags.Button);
            bool pressed = button && data.Has(MonitorFlags.Pressed);
            string status = !online ? "未接続" : data.Has(MonitorFlags.Dashboard) ? "Dashboardで一時停止"
                : !axis ? "スティック未検出" : !button ? "押し込み未検出"
                : data.Has(MonitorFlags.Editing) ? "入力中" : "待機中";
            g.DrawString(status,context,text,18,7);
            if (online) {
                string hand = data.Has(MonitorFlags.Left) ? "左手" : "右手";
                string language = data.Language==2 ? "Morse" : data.Language==1 ? "Alphabet" : "JP";
                string output = data.Output==2 ? "OSC" : data.Output==1 ? "下書き" : "練習";
                g.DrawString(hand+"  /  "+language+"  /  "+output,context,text,new PointF(402,7),right);
            }
            g.DrawLine(border,18,35,402,35);
            const float cx=210, cy=175, radius=101;
            g.DrawEllipse(border,cx-radius,cy-radius,radius*2,radius*2);
            g.DrawLine(border,cx-radius,cy,cx+radius,cy);
            g.DrawLine(border,cx,cy-radius,cx,cy+radius);
            g.DrawString("↑",direction,text,new PointF(cx,54),center);
            g.DrawString("↓",direction,text,new PointF(cx,295),center);
            g.DrawString("←",direction,text,new PointF(cx-radius-20,cy),center);
            g.DrawString("→",direction,text,new PointF(cx+radius+20,cy),center);
            g.FillEllipse(muted,cx-2,cy-2,4,4);
            if (online) {
                float neutral = radius*data.Neutral;
                g.DrawEllipse(guide,cx-neutral,cy-neutral,neutral*2,neutral*2);
                float threshold=radius*data.Direction;
                g.DrawLine(guide,cx-12,cy-threshold,cx+12,cy-threshold);
                g.DrawLine(guide,cx-12,cy+threshold,cx+12,cy+threshold);
                g.DrawLine(guide,cx-threshold,cy-12,cx-threshold,cy+12);
                g.DrawLine(guide,cx+threshold,cy-12,cx+threshold,cy+12);
            }
            if (axis) {
                float length = (float)Math.Sqrt(data.X*data.X+data.Y*data.Y);
                float factor = radius/Math.Max(1,length);
                float x=cx+data.X*factor, y=cy-data.Y*factor;
                if (pressed) g.FillRectangle(text,x-10,y-10,20,20);
                else g.FillEllipse(text,x-10,y-10,20,20);
            }
            g.DrawString(axis ? String.Format("X {0:+0.00;-0.00;0.00}    Y {1:+0.00;-0.00;0.00}",data.X,data.Y) : "X —    Y —",
                         context,text,18,311);
            if (axis && data.Has(MonitorFlags.Editing) && !data.Has(MonitorFlags.Dashboard))
                g.DrawString(data.Has(MonitorFlags.Armed) ? "方向受付可" : "方向受付待ち",
                             context,muted,new PointF(300,311),right);
            g.DrawString(pressed ? "押し込み中" : button ? "押し込みなし" : "押し込み —",context,text,new PointF(402,311),right);
            if (online)
                g.DrawString(String.Format("中央 ≤ {0:0.00}    方向 ≥ {1:0.00}    軸差 ≥ {2:0.00}    順送り ≥ {3:0.00}",
                    data.Neutral,data.Direction,data.Dominance,data.RepeatMinimum),context,muted,18,335);
            g.DrawLine(border,18,360,402,360);
            string word = operation>0 && operation<OperationLabels.Length ? OperationLabels[operation] : OperationLabels[0];
            g.DrawString("認識",context,muted,18,372);
            g.DrawString(word,result,text,76,366);
            g.DrawString("長押し",context,muted,18,416);
            g.DrawRectangle(border,79,420,269,8);
            int progress = online ? data.Hold : -1;
            if (progress>=0) g.FillRectangle(text,79,420,269*Math.Min(1000,progress)/1000f,8);
            g.DrawString(progress>=0 ? (progress/10)+"%" : "—",context,text,new PointF(402,413),right);
        }
    }
}
