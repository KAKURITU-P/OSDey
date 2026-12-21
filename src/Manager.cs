using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Windows.Forms;

sealed class InputListManager : Form {
    readonly DataGridView grid = new DataGridView();
    readonly string path;
    readonly bool symbols;
    static readonly UTF8Encoding utf8 = new UTF8Encoding(false,true);
    static readonly string[] initial = {"I\tうん","I\tおお！","I\tなるほど","I\tありがとう！","I\tちょっと待って","I\tお疲れさま！"};

    Button Make(string title,int x,int y,int width,Action act) {
        var b = new Button {Text=title,Bounds=new Rectangle(x,y,width,40),
            FlatStyle=FlatStyle.Flat,BackColor=Color.White};
        b.Click += delegate { act(); };
        Controls.Add(b);
        return b;
    }
    int Current { get { return grid.CurrentCell == null ? -1 : grid.CurrentCell.RowIndex; } }
    void Shift(int dir) {
        grid.EndEdit();
        int from = Current, to = from+dir;
        if (from<0 || to<0 || to>=grid.Rows.Count) return;
        var row = grid.Rows[from];
        grid.Rows.RemoveAt(from);
        grid.Rows.Insert(to,row);
        grid.CurrentCell = row.Cells[0];
    }
    void ValidateText(string text) {
        if (symbols && text.Length!=1 && !(text.Length==2 && Char.IsSurrogatePair(text,0)))
            throw new InvalidDataException("記号は1件につき1文字です。");
        if (String.IsNullOrWhiteSpace(text) || text.Length>144 || Array.Exists(text.ToCharArray(),Char.IsControl))
            throw new InvalidDataException("空欄・改行は使えません。1件につき144文字以内で入力してください。");
        utf8.GetByteCount(text);
    }
    public InputListManager(string file,bool editSymbols = false) {
        path=file;
        symbols=editSymbols;
        int limit=symbols ? 32 : 100;
        Text=symbols ? "OSDey   /   記号の管理" : "OSDey   /   定型文の管理";
        Font=new Font("Yu Gothic UI",11);
        StartPosition=FormStartPosition.CenterParent;
        FormBorderStyle=FormBorderStyle.FixedDialog;
        MaximizeBox=MinimizeBox=false;
        BackColor=Color.FromArgb(242,247,248);
        ForeColor=Color.FromArgb(25,43,55);
        ClientSize=new Size(658,520);
        Controls.Add(new Label {Text=(symbols ? "記号は1件につき1文字" : "文をクリックして編集") + "   /   上から順に表示（最大" + limit + "件）",
            Bounds=new Rectangle(20,16,620,30)});
        grid.Bounds=new Rectangle(20,52,618,286);
        grid.AllowUserToAddRows=grid.AllowUserToDeleteRows=grid.AllowUserToResizeRows=false;
        grid.RowHeadersVisible=false;
        grid.MultiSelect=false;
        grid.EditMode=DataGridViewEditMode.EditOnEnter;
        grid.BackgroundColor=Color.White;
        grid.RowTemplate.Height=34;
        grid.Columns.Add(new DataGridViewTextBoxColumn {HeaderText=symbols ? "記号" : "定型文",MaxInputLength=symbols ? 2 : 144,
            SortMode=DataGridViewColumnSortMode.NotSortable,AutoSizeMode=DataGridViewAutoSizeColumnMode.Fill});
        grid.Columns.Add(new DataGridViewCheckBoxColumn {HeaderText="即時送信",Width=112,Visible=!symbols,
            SortMode=DataGridViewColumnSortMode.NotSortable});
        Controls.Add(grid);
        string[] defaults=symbols ? new[] {"I\t、","I\t。","I\t！","I\t？","I\tー"} : initial;
        string[] lines=File.Exists(path) ? File.ReadAllLines(path,utf8) : defaults;
        if (lines.Length>limit) throw new InvalidDataException("登録できる件数を超えています。");
        foreach(string line in lines) {
            if (!line.StartsWith("I\t",StringComparison.Ordinal) && !line.StartsWith("S\t",StringComparison.Ordinal))
                throw new InvalidDataException("定型文の保存形式が不正です。");
            if (symbols && line[0]!='I') throw new InvalidDataException("記号の保存形式が不正です。");
            ValidateText(line.Substring(2));
            grid.Rows.Add(line.Substring(2),line[0]=='S');
        }
        Make("＋ 追加",20,350,118,delegate {
            if (grid.Rows.Count>=limit) return;
            int i=grid.Rows.Add("",false);
            grid.CurrentCell=grid.Rows[i].Cells[0];
            grid.Focus();
            grid.BeginEdit(true);
        });
        Make("↑ 上へ",150,350,98,delegate {Shift(-1);});
        Make("↓ 下へ",260,350,98,delegate {Shift(1);});
        Make("削除",540,350,98,delegate {if(Current>=0) grid.Rows.RemoveAt(Current);});
        Controls.Add(new Label {Text=symbols ? "次の待機開始時に「記号」の一覧へ反映します。" : "標準は本文に挿入。即時送信は投稿オン時、右でその定型文だけを投稿します。",
            Bounds=new Rectangle(20,402,620,44),ForeColor=Color.DarkRed});
        CancelButton=Make("キャンセル",356,460,128,Close);
        var save=Make("保存",496,460,142,delegate {
            try { SaveList(); Close(); }
            catch(Exception e) { MessageBox.Show(this,e.Message,"保存できません"); }
        });
        save.ForeColor=Color.White;
        save.BackColor=Color.FromArgb(0,112,107);
    }
    void SaveList() {
        if (!grid.EndEdit()) throw new InvalidDataException("編集中の文を確認してください。");
        var lines=new string[grid.Rows.Count];
        foreach(DataGridViewRow r in grid.Rows) {
            string text=Convert.ToString(r.Cells[0].Value);
            ValidateText(text);
            lines[r.Index]=(!symbols && Convert.ToBoolean(r.Cells[1].Value) ? "S\t" : "I\t")+text;
        }
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try {
            File.WriteAllLines(temp,lines,utf8);
            if (File.Exists(path)) File.Replace(temp,path,null);
            else File.Move(temp,path);
        } finally { if(File.Exists(temp)) File.Delete(temp); }
    }
    public static bool Check() {
        string temp=Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N")+".tsv");
        try {
            using(var f=new InputListManager(temp)) {
                if(f.grid.Rows.Count!=6) return false;
                f.SaveList();
                f.grid.Rows.Add("試験",true);
                f.grid.CurrentCell=f.grid.Rows[6].Cells[0];
                f.Shift(-1);
                f.grid.Rows.RemoveAt(6);
                f.SaveList();
            }
            using(var f=new InputListManager(temp)) {
                if (f.grid.Rows.Count!=6 || (string)f.grid.Rows[5].Cells[0].Value!="試験" ||
                    !(bool)f.grid.Rows[5].Cells[1].Value) return false;
            }
            File.Delete(temp);
            using(var f=new InputListManager(temp,true)) {
                if (f.grid.Rows.Count!=5 || f.grid.Columns[1].Visible) return false;
                f.grid.Rows.RemoveAt(0);
                int added=f.grid.Rows.Add("★",false);
                f.grid.CurrentCell=f.grid.Rows[added].Cells[0];
                while (f.Current>0) f.Shift(-1);
                f.SaveList();
            }
            using(var f=new InputListManager(temp,true)) {
                return f.grid.Rows.Count==5 && (string)f.grid.Rows[0].Cells[0].Value=="★";
            }
        } finally { if(File.Exists(temp)) File.Delete(temp); }
    }
}

sealed class Manager : Form {
    readonly Color ink = Color.FromArgb(25, 43, 55);
    readonly Color teal = Color.FromArgb(0, 112, 107);
    readonly ComboBox hand, alphabet, display, delay;
    readonly CheckBox sound, post, live, shortcut, typing;
    static readonly string PreferencesDirectory = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"OSDey");
    static readonly string Preferences = Path.Combine(PreferencesDirectory,"preferences-v3.txt");
    static readonly string RotationPreferences = Path.Combine(PreferencesDirectory,"preferences-v2.txt");
    static readonly string LegacyPreferences = Path.Combine(PreferencesDirectory,"preferences-v1.txt");
    readonly Label state, detail, route;
    readonly Button run, cycle, phrases, symbols;
    Process worker;
    MonitorChannel monitorChannel;
    InputMonitor inputMonitor;
    bool closing, stopping;
    string failure;

    Label Caption(string text, int x, int y, int w, int h, float size, Color color, bool bold = false) {
        var l = new Label {
            Text = text, Bounds = new Rectangle(x,y,w,h), ForeColor = color,
            Font = new Font("Yu Gothic UI",size,bold ? FontStyle.Bold : FontStyle.Regular),
            TextAlign = ContentAlignment.MiddleLeft, AutoEllipsis = true
        };
        Controls.Add(l);
        return l;
    }

    ComboBox Choice(string title, int x, int y, int width, params string[] values) {
        Caption(title,x,y,width,24,10,ink,true);
        var c = new ComboBox { Bounds = new Rectangle(x,y+27,width,32),
            DropDownStyle = ComboBoxStyle.DropDownList, AccessibleName = title };
        c.Items.AddRange(values);
        c.SelectedIndex = 0;
        Controls.Add(c);
        return c;
    }

    Button ActionButton(string title,int x,int y,int width,int height,bool primary = false) {
        var b = new Button { Text = title, Bounds = new Rectangle(x,y,width,height),
            FlatStyle = FlatStyle.Flat, BackColor = primary ? teal : Color.White,
            ForeColor = primary ? Color.White : ink };
        b.FlatAppearance.BorderColor = Color.FromArgb(197,212,218);
        b.FlatAppearance.BorderSize = primary ? 0 : 1;
        Controls.Add(b);
        return b;
    }

    readonly string[] anchors = {"billboard","controller","wrist","head"};
    readonly int[][] defaults = {
        new[] {0,12,0,27,90,0,0,0}, new[] {0,10,0,24,90,0,0,0},
        new[] {0,5,12,19,90,0,0,0}, new[] {0,-20,-90,54,90,0,0,0}
    };
    readonly TrackBar[] bars = new TrackBar[5];
    readonly Label[] readings = new Label[5];
    readonly NumericUpDown[] rotation = new NumericUpDown[3];
    readonly NumericUpDown repeatDelay = new NumericUpDown {
        Maximum=600, Minimum=150, Value=300, Increment=25,
        Bounds=new Rectangle(270,248,100,30), AccessibleName="上下の順送り間隔（ms）"
    };
    readonly Timer apply = new Timer { Interval = 60 };
    ComboBox anchor;
    Label hint;
    int[][] settings;
    bool loading;
    string Placement() {
        int i = anchor.SelectedIndex;
        var values = Array.ConvertAll(settings[i], value => value.ToString(System.Globalization.CultureInfo.InvariantCulture));
        return anchors[i] + "," + String.Join(",",values,0,i == 1 || i == 2 ? values.Length : bars.Length);
    }
    void Adjust(int index) {
        var value = bars[index].Value;
        readings[index].Text = value + (index == 4 ? " %" : " cm");
        if (loading) return;
        settings[anchor.SelectedIndex][index] = value;
        if (worker != null && !stopping) apply.Start();
    }
    void LoadPlacement() {
        int i = anchor.SelectedIndex;
        loading = true;
        bars[2].Maximum = i == 3 ? -20 : 50;
        bars[2].Minimum = i == 3 ? -150 : -50;
        for (int b=0; b<bars.Length; ++b) {
            bars[b].Value = settings[i][b];
            Adjust(b);
        }
        for (int axis=0;axis<rotation.Length;++axis) {
            rotation[axis].Enabled = i == 1 || i == 2;
            rotation[axis].Value = settings[i][bars.Length+axis];
        }
        hint.Text = new[] {
            "入力側の手を追い、表示面は顔を向きます。",
            "スティックを使う手の位置と回転に追従。",
            "手首寄りに移動し、上向きに傾けます。",
            "視界の同じ位置に固定します。"
        }[i];
        loading = false;
        if (worker != null && !stopping) apply.Start();
    }
    ComboBox PlacementPanel() {
        settings = Array.ConvertAll(defaults, a => (int[])a.Clone());
        Controls.Add(new Panel {Bounds=new Rectangle(510,117,1,439), BackColor=Color.FromArgb(211,222,227)});
        Caption("オーバーレイ",534,116,358,32,15,ink,true);
        var mode = Choice("表示モード",534,154,126,"Compact","Full","Minimal","Hidden");
        anchor = Choice("追従方式",674,154,218,"Billboard  /  顔を向く","Controller  /  手に固定",
                        "Wrist  /  手首","Head  /  視界に固定");
        hint = Caption("",534,213,358,27,10,ink);
        string[] names = {"左右","上下","前後","幅（Full基準）","不透明度"};
        int[] min = {-50,-50,-50,10,10};
        int[] max = {50,50,50,80,100};
        for (int i=0; i<bars.Length; ++i) {
            int b = i, y = 251 + i*38;
            Caption(names[i],534,y,112,29,10,ink,true);
            readings[i] = Caption("",832,y,60,29,10,ink,true);
            readings[i].TextAlign = ContentAlignment.MiddleRight;
            bars[i] = new TrackBar { TickStyle = TickStyle.None, AutoSize = false,
                Minimum = min[i], Maximum = max[i], Bounds = new Rectangle(646,y,184,30),
                AccessibleName = names[i], SmallChange = 1, LargeChange = 5 };
            bars[i].ValueChanged += delegate { Adjust(b); };
            Controls.Add(bars[i]);
        }
        var reset = ActionButton("この方式を初期値に戻す",534,526,194,36);
        var monitorButton = ActionButton("入力モニターを開く",742,526,150,36);
        monitorButton.Click += delegate { OpenInputMonitor(); };
        string[] axes = {"上下傾き（°）","左右向き（°）","画面傾き（°）"};
        for (int axis=0;axis<rotation.Length;++axis) {
            int index=axis, x=534+axis*120;
            Caption(axes[axis],x,451,110,24,9,ink,true);
            rotation[axis] = new NumericUpDown {
                Bounds=new Rectangle(x,478,105,30), Minimum=-180, Maximum=180,
                Increment=5, AccessibleName=axes[axis]
            };
            rotation[axis].ValueChanged += delegate {
                if (loading) return;
                settings[anchor.SelectedIndex][bars.Length+index] = (int)rotation[index].Value;
                if (worker != null && !stopping) apply.Start();
            };
            Controls.Add(rotation[axis]);
        }
        reset.Click += delegate {
            int i = anchor.SelectedIndex;
            settings[i] = (int[])defaults[i].Clone();
            LoadPlacement();
        };
        anchor.SelectedIndexChanged += delegate { LoadPlacement(); };
        apply.Tick += delegate {
            apply.Stop();
            if (worker != null && !stopping) Command("P" + Placement() + "\n");
        };
        LoadPlacement();
        return mode;
    }

    public Manager() {
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        Text = "OSDey   /   v0.1.0-Beta3";
        Font = new Font("Yu Gothic UI",11);
        BackColor = Color.FromArgb(242,247,248);
        ForeColor = ink;
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(920,642);
        display = PlacementPanel();
        Caption("OSDey",28,16,205,49,25,ink,true);
        Caption("v0.1.0-Beta3",30,65,162,23,9,ink);
        state = Caption("停止中",324,23,568,34,15,teal,true);
        detail = Caption("SteamVRを起動し、使用する手を選んでください。",324,58,568,27,10,ink);
        Controls.Add(new Panel {Bounds=new Rectangle(28,100,864,1), BackColor=Color.FromArgb(211,222,227)});

        Caption("入力",28,116,462,32,15,ink,true);
        hand = Choice("スティック",28,154,222,"右手","左手");
        alphabet = Choice("英語入力",270,154,222,"Alphabet","Morse");
        delay = Choice("長押し時間",28,221,222,"1.0 秒","0.5 秒","0.8 秒","1.5 秒","2.0 秒");
        Caption("上下の順送り間隔（ms）",270,221,222,24,10,ink,true);
        sound = new CheckBox { Text="操作時に振動", Checked=true, Bounds=new Rectangle(270,285,222,32) };
        live = new CheckBox { Text="Mozc ライブ変換", Checked=true, Bounds=new Rectangle(28,285,222,32) };
        shortcut = new CheckBox { Text="2回押しで定型文", Checked=true, Bounds=new Rectangle(28,317,222,30) };
        post = new CheckBox { Text="VRChat に即時投稿", Bounds=new Rectangle(28,392,222,32) };
        typing = new CheckBox { Text="入力中を通知（投稿時）", Bounds=new Rectangle(270,392,222,32) };
        phrases = ActionButton("定型文を管理",28,524,222,36);
        phrases.Click += delegate {
            try {
                string file = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"OSDey","phrases.tsv");
                using (var form = new InputListManager(file)) form.ShowDialog(this);
            } catch (Exception ex) { MessageBox.Show(this,ex.Message,"定型文を開けません"); }
        };
        Controls.AddRange(new Control[] {sound,post,live,shortcut,typing,repeatDelay});
        Caption("VRChat",28,355,462,32,15,ink,true);
        route = Caption("",28,426,464,28,10,teal,true);
        post.CheckedChanged += delegate { UpdateOutput(); };
        UpdateOutput();
        Caption("中央で長押し   入力開始 / 待機　 短押し   日英切替\n左で削除（Root初期位置）　送信 ↑ → →（Morse → →）",534,574,358,47,9,ink);
        Controls.Add(new Panel {Bounds=new Rectangle(28,571,864,1), BackColor=Color.FromArgb(211,222,227)});
        run = ActionButton("待機を開始",28,586,222,38,true);
        cycle = ActionButton("表示を切り替え",270,586,222,38);
        cycle.Enabled = false;
        var startup = new CheckBox {
            Text = "VRChatのPCVR起動時にOSDeyを待機させる",
            Bounds = new Rectangle(28,454,462,30), Checked = Startup.Enabled()
        };
        bool updatingStartup = false;
        startup.CheckedChanged += delegate {
            if (updatingStartup) return;
            try { Startup.Set(startup.Checked); }
            catch (Exception ex) {
                updatingStartup = true;
                startup.Checked = Startup.Enabled();
                updatingStartup = false;
                MessageBox.Show(this,ex.Message,"VRChat連動の設定を変更できません");
            }
        };
        Controls.Add(startup);
        Caption("定型文と記号",28,489,462,31,15,ink,true);
        symbols = ActionButton("記号を管理",270,524,222,36);
        symbols.Click += delegate {
            try {
                using (var form = new InputListManager(Path.Combine(PreferencesDirectory,"symbols.tsv"),true))
                    form.ShowDialog(this);
            } catch (Exception ex) { MessageBox.Show(this,ex.Message,"記号を開けません"); }
        };
        run.Click += delegate { if (worker == null) StartWorker(); else StopWorker(); };
        cycle.Click += delegate {
            if (Command("D")) {
                int[] next = {2,0,3,1};
                display.SelectedIndex = next[display.SelectedIndex];
            }
        };
        FormClosed += delegate {
            if (inputMonitor != null) inputMonitor.Close();
            DisconnectMonitor();
        };
        FormClosing += delegate(object sender, FormClosingEventArgs args) {
            if (worker != null) {
                args.Cancel = true;
                closing = true;
                StopWorker();
            }
        };
    }
    void SavePrefs(string file) {
        // Save the mode with the other preferences. Text stays in the current session.
        var data = new System.Collections.Generic.List<int> {
            hand.SelectedIndex, alphabet.SelectedIndex, display.SelectedIndex, delay.SelectedIndex,
            anchor.SelectedIndex, sound.Checked?1:0, live.Checked?1:0, shortcut.Checked?1:0, typing.Checked?1:0
        };
        foreach (int[] row in settings) data.AddRange(row);
        data.Add((int)repeatDelay.Value);
        data.Add(post.Checked ? 1 : 0);
        Directory.CreateDirectory(Path.GetDirectoryName(file));
        string tmp=file+"."+Guid.NewGuid().ToString("N")+".tmp";
        try {
            File.WriteAllText(tmp,String.Join(",",data));
            if(File.Exists(file)) File.Replace(tmp,file,null);
            else File.Move(tmp,file);
        } finally { if(File.Exists(tmp)) File.Delete(tmp); }
    }
    bool LoadPrefs(string file) {
        if(!File.Exists(file)) return true;
        int[] values;
        try {
            if(new FileInfo(file).Length>1024) return false;
            values=Array.ConvertAll(File.ReadAllText(file).Split(','),s=>Int32.Parse(s));
        } catch(Exception) { return false; }
        int placementWithRotation = 9+settings.Length*defaults[0].Length;
        bool hasPostPreference = values.Length == placementWithRotation+2;
        bool hasRepeatDelay = hasPostPreference || values.Length == placementWithRotation+1;
        int placementEnd = values.Length - (hasPostPreference ? 2 : hasRepeatDelay ? 1 : 0);
        int postValue = hasPostPreference ? values[placementEnd+1] : 0;
        int fieldsPerAnchor = (placementEnd-9)/settings.Length;
        int delayValue = hasRepeatDelay ? values[placementEnd] : 300;
        if (postValue < 0 || postValue > 1 ||
            delayValue < repeatDelay.Minimum || delayValue > repeatDelay.Maximum ||
            placementEnd != 9+settings.Length*fieldsPerAnchor ||
            (fieldsPerAnchor != bars.Length && fieldsPerAnchor != defaults[0].Length)) return false;
        ComboBox[] fields={hand,alphabet,display,delay,anchor};
        CheckBox[] flags={sound,live,shortcut,typing};
        for(int i=0;i<9;i++)
            if(values[i]<0 || values[i]>=(i<5 ? fields[i].Items.Count : 2)) return false;
        var next=Array.ConvertAll(defaults,a=>(int[])a.Clone());
        int k=9;
        for(int i=0;i<next.Length;i++) for(int b=0;b<fieldsPerAnchor;b++){
            int v=values[k++];
            int min=b>=bars.Length ? -180 : b==2 ? (i==3 ? -150 : -50) : bars[b].Minimum;
            int max=b>=bars.Length ? 180 : b==2 ? (i==3 ? -20 : 50) : bars[b].Maximum;
            if(v<min || v>max) return false;
            next[i][b]=v;
        }
        settings=next;
        repeatDelay.Value=delayValue;
        post.Checked=postValue==1;
        for(int i=0;i<fields.Length;i++) fields[i].SelectedIndex=values[i];
        for(int i=0;i<flags.Length;i++) flags[i].Checked=values[5+i]!=0;
        LoadPlacement();
        return true;
    }
    void UpdateOutput() {
        route.Text = post.Checked ? "投稿オン   送信・即送で周囲に表示されます" : "送信オフ   練習用 / VRChat には届きません";
        route.ForeColor = post.Checked ? Color.DarkRed : teal;
    }
    string Arguments() {
        int[] ms = {1000,500,800,1500,2000};
        return (hand.SelectedIndex == 0 ? "right" : "left") + " --managed --display " +
            display.Text.ToLowerInvariant() + " --hold-ms " + ms[delay.SelectedIndex] +
            (post.Checked ? " --osc" : "") + (alphabet.SelectedIndex == 1 ? " --morse" : "") +
            (post.Checked && typing.Checked ? " --typing" : "") + (shortcut.Checked ? "" : " --no-double-click") +
            (repeatDelay.Value == 300 ? "" : " --repeat-ms " + ((int)repeatDelay.Value).ToString(System.Globalization.CultureInfo.InvariantCulture)) +
            (live.Checked ? "" : " --kana-only") + (sound.Checked ? "" : " --no-haptics") + " --anchor " + Placement();
    }
    void Busy(bool busy) {
        foreach (Control c in new Control[] {hand,alphabet,display,delay,sound,post,live,phrases,shortcut,typing,repeatDelay,symbols}) c.Enabled = !busy;
        cycle.Enabled = busy;
        run.Enabled = true;
        if (busy) cycle.Focus();
        run.Text = busy ? "停止して本文を消去" : "待機を開始";
        run.BackColor = busy ? ink : teal;
    }
    void Report(string line) {
        if (stopping || String.IsNullOrEmpty(line)) return;
        if (line.Contains("NO POSE")) state.Text = "追跡待ち   Head で視界に固定できます";
        else if (line.Contains("override OFF")) state.Text = "SteamVR の入力優先度設定がオフです";
        else if (line.Contains("DASHBOARD")) state.Text = "一時停止中   Dashboard を閉じてください";
        else if (line.Contains("NO AXIS")) state.Text = "スティック未検出";
        else if (line.Contains("AXIS ONLY")) state.Text = "押し込みの割り当てを確認してください";
        else if (line.Contains("KANA ONLY")) state.Text = "かな入力のみ   Node.js と mozc フォルダーを確認";
        else if (line.Contains("STANDBY")) state.Text = "待機中   中央で長押しして開始";
        else if (line.Contains("INPUT")) state.Text = "入力中   長押しで待機に戻る";
        detail.Text = line;
    }
    void OpenInputMonitor() {
        if (inputMonitor != null) {
            if (inputMonitor.WindowState==FormWindowState.Minimized)
                inputMonitor.WindowState=FormWindowState.Normal;
            inputMonitor.Activate();
            return;
        }
        var window = new InputMonitor();
        inputMonitor = window;
        window.FormClosed += delegate { inputMonitor = null; };
        window.Connect(monitorChannel);
        window.Show();
    }

    void DisconnectMonitor() {
        if (inputMonitor != null) inputMonitor.Connect(null);
        if (monitorChannel != null) monitorChannel.Dispose();
        monitorChannel = null;
    }

    void StartWorker() {
        foreach (var other in Process.GetProcessesByName("osdey-vr")) {
            using (other) {
                if (!other.HasExited) {
                    state.Text = "OSDey がすでに起動しています";
                    detail.Text = "旧版はコンソールの Q で終了してから開始してください。";
                    return;
                }
            }
        }
        string file = Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"osdey-vr.exe");
        string arguments = Arguments();
        try {
            monitorChannel = new MonitorChannel();
            if (inputMonitor != null) inputMonitor.Connect(monitorChannel);
            arguments += " --monitor-map " + monitorChannel.Token;
        } catch (IOException) {
            DisconnectMonitor();
        } catch (UnauthorizedAccessException) {
            DisconnectMonitor();
        }
        var child = new Process();
        child.StartInfo = new ProcessStartInfo(file,arguments) {
            UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true,
            RedirectStandardOutput = true, RedirectStandardError = true,
            StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8
        };
        worker = child;
        failure = "";
        stopping = false;
        Busy(true);
        state.Text = "SteamVR に接続中";
        detail.Text = hand.Text + "  /  " + display.Text;
        child.OutputDataReceived += delegate(object sender, DataReceivedEventArgs e) {
            if (e.Data != null && !IsDisposed)
                BeginInvoke((Action)delegate { if (worker == child) Report(e.Data); });
        };
        child.ErrorDataReceived += delegate(object sender, DataReceivedEventArgs e) {
            if (e.Data != null) failure = e.Data;
        };
        try {
            child.Start();
            child.BeginOutputReadLine();
            child.BeginErrorReadLine();
            System.Threading.Tasks.Task.Factory.StartNew(delegate {
                child.WaitForExit();
                BeginInvoke((Action)delegate {
                    int exit = child.ExitCode;
                    child.Dispose();
                    worker = null;
                    DisconnectMonitor();
                    Busy(false);
                    state.Text = exit == 0 ? "停止中" : "起動または接続に失敗";
                    detail.Text = exit == 0 ? "待機を開始できます。" : failure + " (" + exit + ")";
                    if (closing) Close();
                });
            });
        } catch (Exception e) {
            child.Dispose();
            worker = null;
            DisconnectMonitor();
            Busy(false);
            state.Text = "起動できません";
            detail.Text = e.Message;
        }
    }
    bool Command(string key) {
        if (worker == null || worker.HasExited) return false;
        try {
            byte[] bytes = Encoding.ASCII.GetBytes(key);
            worker.StandardInput.BaseStream.Write(bytes,0,bytes.Length);
            worker.StandardInput.BaseStream.Flush();
            return true;
        } catch (IOException) { return false; }
    }
    void StopWorker() {
        if (stopping) return;
        stopping = true;
        cycle.Enabled = run.Enabled = false;
        state.Text = "停止中…";
        Command("Q");
    }
    [STAThread]
    static int Main(string[] args) {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        string command = args.Length == 1 ? args[0] : "";
        if (command == "--watch-vrchat") return Startup.Watch();
        if (command == "--disable-vrchat-startup") return Startup.Disable();
        bool checkOnly = command == "--check";
        bool first;
        using (var instance = new System.Threading.Mutex(true,
                   checkOnly ? null : @"Local\OSDey_Manager_Beta",out first))
        using (var window = first ? new Manager() : null) {
            if (!first) return 0;
            if (args.Length == 1 && args[0] == "--check") {
                if (window.Arguments() != "right --managed --display compact --hold-ms 1000 --anchor billboard,0,12,0,27,90") return 1;
                if (!InputListManager.Check()) return 7;
                window.live.Checked = false;
                if (!window.Arguments().Contains("--kana-only")) return 4;
                window.live.Checked = true;
                window.post.Checked = true;
                window.hand.SelectedIndex = 1;
                window.display.SelectedIndex = 1;
                if (window.Arguments() != "left --managed --display full --hold-ms 1000 --osc --anchor billboard,0,12,0,27,90") return 2;
                window.anchor.SelectedIndex = 3;
                if (window.Placement() != "head,0,-20,-90,54,90") return 4;
                window.bars[2].Value = -75;
                window.anchor.SelectedIndex = 2;
                if (window.Placement() != "wrist,0,5,12,19,90,0,0,0") return 5;
                window.rotation[0].Value = 15;
                window.rotation[1].Value = -20;
                window.anchor.SelectedIndex = 3;
                if (window.Placement() != "head,0,-20,-75,54,90") return 6;
                string temp=Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N")+".txt");
                try {
                    window.shortcut.Checked=false;
                    window.typing.Checked=true;
                    window.repeatDelay.Value=450;
                    window.SavePrefs(temp);
                    using(var restored=new Manager()) {
                        if(!restored.LoadPrefs(temp) || !restored.post.Checked || !restored.Arguments().Contains("--typing")
                           || !restored.Arguments().Contains("--no-double-click") || restored.Placement()!=window.Placement()
                           || restored.hand.SelectedIndex!=1 || restored.display.SelectedIndex!=1) return 8;
                        if (!restored.Arguments().Contains("--repeat-ms 450")) return 13;
                        restored.anchor.SelectedIndex=2;
                        if(restored.Placement()!="wrist,0,5,12,19,90,15,-20,0") return 11;
                        File.WriteAllText(temp,"1,0,1,0,2,1,1,1,1,0,12,0,27,90,0,10,0,24,90,0,5,12,19,90,0,-20,-75,54,90");
                        if(!restored.LoadPrefs(temp) || restored.Placement()!="wrist,0,5,12,19,90,0,0,0" ||
                           restored.repeatDelay.Value!=300 || restored.post.Checked || restored.Arguments().Contains("--osc"))
                            return 12;
                        restored.post.Checked=true;
                        if(!restored.Arguments().Contains("--typing")) return 9;
                        restored.post.Checked=false;
                        restored.SavePrefs(temp);
                        restored.post.Checked=true;
                        if(!restored.LoadPrefs(temp) || restored.post.Checked || restored.Arguments().Contains("--osc")) return 14;
                        File.WriteAllText(temp,"bad");
                        if(restored.LoadPrefs(temp)) return 10;
                    }
                } finally { if(File.Exists(temp)) File.Delete(temp); }
                window.Report("L INPUT / POST");
                return window.state.Text.StartsWith("入力中") ? 0 : 3;
            }
            string saved = File.Exists(Preferences) ? Preferences :
                File.Exists(RotationPreferences) ? RotationPreferences : LegacyPreferences;
            if(!window.LoadPrefs(saved)) window.detail.Text="設定を読み込めないため初期値で起動しました。";
            Action savePreferences = delegate {
                try { window.SavePrefs(Preferences); }
                catch(Exception ex) { MessageBox.Show(ex.Message,"設定を保存できません"); }
            };
            window.post.CheckedChanged += delegate { savePreferences(); };
            window.FormClosed += delegate { savePreferences(); };
            if (command == "--vrchat-start" && Startup.Enabled()) {
                window.Shown += delegate { window.StartWorker(); };
            }
            Application.Run(window);
        }
        return 0;
    }
}
