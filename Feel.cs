using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Globalization;
using System.Drawing;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Forms;

class Feel : Form {
    static readonly string folder=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string file=Path.Combine(folder,"ShoulderGuard.ini");
    static readonly string dll=Path.Combine(folder,"ShoulderGuard.dll");
    static readonly string[] keys={"QuadFilter","Rapid","HoldGuard","Transfer","Press","Rise","Travel"};
    static readonly int[] low={0,0,0,0,16,20,48}, high={1,1,1,1,96,70,115}, defaults={1,1,1,0,32,36,72};
    static readonly bool zh=CultureInfo.CurrentUICulture.TwoLetterISOLanguageName=="zh";
    static string T(string cn,string en){return zh?cn:en;}
    static string layout(){
        string path=Path.Combine(folder,"config.toml");
        if(!File.Exists(path))return "—";
        var m=Regex.Matches(File.ReadAllText(path),@"(?m)^buttons\s*=\s*\[""(TRIANGLE|CIRCLE|CROSS|SQUARE)""\]\s*keys\s*=\s*\[""CONTROLLER_([LR][12])""\]");
        string[] names={"TRIANGLE","CIRCLE","CROSS","SQUARE"},signs={"△","○","×","□"};
        if(m.Count!=4)return "—";
        return string.Join("     ",m.Cast<Match>().OrderBy(x=>x.Groups[2].Value).Select(x=>x.Groups[2].Value+"  "+signs[Array.IndexOf(names,x.Groups[1].Value)]).ToArray());
    }
    // Missing options inherit DLL defaults. Reject duplicates and other sections
    // instead of silently editing an ambiguous file. Keep unknown fields intact.
    static Regex field(int i){
        return new Regex(@"(?im)^[ \t]*"+keys[i]+@"[ \t]*=[ \t]*([^\r\n]*?)[ \t]*(?=\r?$)");
    }
    static int[] read(string s){
        if(s==null)return (int[])defaults.Clone();
        if(!Regex.IsMatch(s,@"(?im)^\[ShoulderGuard\][ \t]*\r?$") || Regex.Matches(s,@"(?m)^[ \t]*\[").Count!=1)
            throw new Exception(T("无法识别配置文件。","Expected one [ShoulderGuard] section."));
        int[] a=(int[])defaults.Clone();
        for(int i=0;i<a.Length;i++){
            var m=field(i).Matches(s);
            if(m.Count==0)continue;
            if(m.Count!=1 || !int.TryParse(m[0].Groups[1].Value,NumberStyles.None,CultureInfo.InvariantCulture,out a[i]) || a[i]<low[i] || a[i]>high[i])
                throw new Exception(T("请检查选项 ","Check option ")+keys[i]);
        }
        return a;
    }
    static string render(string s,int[] v){
        read(s);
        if(s==null)s="[ShoulderGuard]\r\n";
        string nl=s.Contains("\r\n")?"\r\n":"\n";
        for(int i=0;i<keys.Length;i++){
            Regex r=field(i);
            string line=keys[i]+"="+v[i].ToString(CultureInfo.InvariantCulture);
            if(r.IsMatch(s))s=r.Replace(s,line);
            else s+=(s.EndsWith("\n")?"":nl)+line+nl;
        }
        if(!read(s).SequenceEqual(v))throw new Exception("INI validation failed");
        return s;
    }
    static string load(string path){return File.Exists(path)?File.ReadAllText(path):null;}
    static void commit(string dest,string before,string after){
        string stamp=Guid.NewGuid().ToString("N"),tmp=dest+"."+stamp+".tmp";
        try{
            File.WriteAllText(tmp,after,new UTF8Encoding(false));
            if(load(dest)!=before)throw new Exception(T("配置已变化，请重新打开。","File changed. Please reopen this tool."));
            if(before==null)File.Move(tmp,dest);
            else File.Replace(tmp,dest,dest+"."+stamp+".bak");
        }finally{if(File.Exists(tmp))File.Delete(tmp);}
    }
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
    static extern IntPtr LoadLibraryEx(string path,IntPtr file,uint flags);
    [DllImport("kernel32.dll",ExactSpelling=true)]
    static extern IntPtr GetProcAddress(IntPtr module,string name);
    [DllImport("kernel32.dll")] static extern bool FreeLibrary(IntPtr module);
    [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(uint rights,bool inherit,int process);
    [DllImport("kernel32.dll")] static extern bool ReadProcessMemory(IntPtr handle,IntPtr addr,[Out] byte[] data,UIntPtr count,out UIntPtr done);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    // Resolve the data export from the matching local DLL without running its
    // entry point (DONT_RESOLVE_DLL_REFERENCES). Never call a function in it.
    static int dataOffset(){
        IntPtr m=LoadLibraryEx(dll,IntPtr.Zero,1);
        if(m==IntPtr.Zero)return -1;
        try{
            IntPtr p=GetProcAddress(m,"telemetry");
            long offset=p.ToInt64()-m.ToInt64();
            if(offset<0 || offset>int.MaxValue || Marshal.ReadInt32(p)!=0x0301)return -1;
            return (int)offset;
        }finally{FreeLibrary(m);}
    }
    static string counts(){
        var games=Process.GetProcessesByName("DivaMegaMix");
        try{
            if(games.Length!=1)return T("进入游戏后可查看本次计数。","Start the game to see session counts.");
            var game=games[0];
            foreach(ProcessModule mod in game.Modules){
                if(!mod.FileName.Equals(dll,StringComparison.OrdinalIgnoreCase))continue;
                int rva=dataOffset();
                if(rva<0 || rva>mod.ModuleMemorySize-128)break;
                IntPtr h=OpenProcess(0x10,false,game.Id);
                if(h==IntPtr.Zero)break;
                try{
                    UIntPtr got;
                    byte[] buf=new byte[128];
                    if(!ReadProcessMemory(h,IntPtr.Add(mod.BaseAddress,rva),buf,(UIntPtr)128,out got)||got.ToUInt64()!=128)break;
                    uint[] v=new uint[32];Buffer.BlockCopy(buf,0,v,0,128);
                    if(v[0]!=0x0301 || v[1]<2)break;
                    if(v[22]==0)return T("本次使用原版 HOLD 规则。","Stock HOLD rules are active.");
                    if(v[26]!=1)return T("独立 HOLD 未加载，请检查版本。","HOLD option unavailable. Check versions.");
                    return String.Format(T("已保留","Preserved")+"    □ {0}      △ {1}      × {2}      ○ {3}",v[16],v[15],v[14],v[13]);
                }finally{CloseHandle(h);}
            }
        }catch(Exception){return T("暂时无法读取，请稍后刷新。","Unavailable. Try refreshing later.");}
        finally{foreach(var g in games)g.Dispose();}
        return T("未检测到运行中的 ShoulderGuard 0.3.1。","ShoulderGuard 0.3.1 is not active.");
    }

    string original;
    CheckBox[] boxes=new CheckBox[4];
    NumericUpDown[] nums=new NumericUpDown[3];
    Color ink=Color.FromArgb(23,52,74),teal=Color.FromArgb(0,105,100);
    Label label(string s,int x,int y,int w,int h,int pt,bool bold){
        Label l=new Label{Text=s,Font=new Font(Font.FontFamily,pt,bold?FontStyle.Bold:FontStyle.Regular),ForeColor=ink,TextAlign=ContentAlignment.MiddleLeft};
        l.SetBounds(x,y,w,h);Controls.Add(l);return l;
    }
    Button action(string s,int x,int y,int w,bool on){
        Button b=new Button{Text=s,ForeColor=on?Color.White:teal,BackColor=on?teal:Color.White,FlatStyle=FlatStyle.Flat};
        b.SetBounds(x,y,w,39);Controls.Add(b);return b;
    }
    void set(int[] v){
        for(int i=0;i<4;i++)boxes[i].Checked=v[i]==1;
        for(int i=0;i<3;i++)nums[i].Value=v[i+4];
    }
    int[] values(){return boxes.Select(b=>b.Checked?1:0).Concat(nums.Select(n=>(int)n.Value)).ToArray();}
    Feel(){
        original=load(file);
        Text="DIVA ShoulderGuard  0.3.1";StartPosition=FormStartPosition.CenterScreen;
        Font=new Font(zh?"Microsoft YaHei UI":"Segoe UI",10);BackColor=Color.White;ForeColor=ink;FormBorderStyle=FormBorderStyle.FixedDialog;
        MaximizeBox=false;AutoScaleMode=AutoScaleMode.None;ClientSize=new Size(638,670);
        label(T("功能与扳机手感","Features and trigger response"),23,11,590,36,16,true);
        label(T("当前键位（只读）     ","Layout (read only)     ")+layout(),25,49,590,29,10,true);
        string[] titles={T("过滤肩键四键齐按","Filter shoulder quads"),T("L2 / R2 快速复位","L2 / R2 rapid reset"),T("扳机 HOLD 防误松","Protect sustained triggers"),T("肩键独立 HOLD（练习用）","Independent shoulder HOLD (practice)")};
        string[] notes={
            T("仅过滤与单键映射冲突的原生肩键四押。","Remove conflicting native four-note shoulder bindings."),
            T("USB 连接的 DS4 可在部分回弹后再次触发。","Allow another press after partial release on a wired DS4."),
            T("扳机按住 HOLD 时，降低轻微回弹导致误断的概率。需要快速复位。","Require a deeper release during a trigger HOLD. Requires rapid reset."),
            T("肩键和面键或十字键同音补打时保留原 HOLD，可能影响得分。","Keep HOLD during same-note shoulder ↔ face or D-pad taps. May affect score.")};
        for(int i=0;i<4;i++){
            int y=85+60*i;
            CheckBox b=boxes[i]=new CheckBox{Text=titles[i],ForeColor=teal,Font=new Font(Font.FontFamily,11,FontStyle.Bold)};
            b.SetBounds(26,y,582,29);Controls.Add(b);label(notes[i],46,y+28,582,24,9,false);
        }
        string[] rows={T("初次触发","First press"),T("再次下压","Re-press"),T("复位回弹","Release")};
        string[] info={T("越小，轻按越容易触发","Lower for a lighter first press"),T("越大，再次触发所需的行程越长","Higher for a larger second squeeze"),T("越小，松得越浅也能复位","Lower to reset with less release")};
        for(int i=0;i<3;i++){
            int y=333+i*38;label(rows[i],26,y,110,30,10,true);
            var n=nums[i]=new NumericUpDown{Minimum=low[i+4],Maximum=high[i+4],TextAlign=HorizontalAlignment.Center};
            n.SetBounds(140,y+2,84,30);Controls.Add(n);label(info[i],245,y,374,30,10,false);
        }
        Action refreshEnabled=delegate{boxes[2].Enabled=boxes[1].Checked;foreach(var n in nums)n.Enabled=boxes[1].Checked;};
        boxes[1].CheckedChanged+=delegate{refreshEnabled();};
        var tip=label(T("行程按 0–255 计算。退出游戏后保存，下次启动生效。只写入 ShoulderGuard.ini。","0–255 scale. Close the game to save. Only ShoulderGuard.ini will change."),25,451,590,40,9,false);
        Button reset=action(T("恢复默认","Defaults"),27,500,148,false),save=action(T("保存设置","Save settings"),453,500,158,true);
        reset.Click+=delegate{set(defaults);tip.Text=T("已选择默认值，保存后生效。","Defaults selected. Save to apply.");};
        save.Click+=delegate{try{
            var games=Process.GetProcessesByName("DivaMegaMix");
            foreach(var game in games)game.Dispose();
            if(games.Length!=0)throw new Exception(T("请先退出游戏再保存。","Please close the game first."));
            string next=render(original,values());
            if(next==original){tip.Text=T("设置未变化。","No changes.");return;}
            commit(file,original,next);original=next;tip.Text=T("已保存，下次启动游戏时生效。","Saved. Restart the game to apply.");
        }catch(Exception ex){MessageBox.Show(ex.Message,Text);}};
        Label summary=label(counts(),26,564,448,39,10,true);
        summary.ForeColor=teal;
        Button refresh=action(T("刷新计数","Refresh"),487,564,124,false);
        refresh.Click+=delegate{summary.Text=counts();};
        label(T("统计本次启动以来保留 HOLD 的次数，不代表命中数。","Counts show preserved HOLDs this session. They do not measure note accuracy."),25,613,600,32,9,false);
        set(read(original));refreshEnabled();
    }
    static int check(){
        if(dataOffset()<=0)return 2;
        string sample=File.ReadAllText(Path.Combine(folder,"ShoulderGuard.example.ini"));
        if(!read(sample).SequenceEqual(defaults))return 3;
        string legacy="[ShoulderGuard]\r\n; preserved\r\nRapid=1\r\nTransfer=1\r\nPress=28\r\nRise=41\r\nTravel=78\r\nExtra=9\r\n";
        if(!read(legacy).SequenceEqual(new[]{1,1,1,1,28,41,78}))return 4;
        string dir=Directory.CreateDirectory(Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N"))).FullName;
        string path=Path.Combine(dir,"test.ini");
        try{
            using(var ui=new Feel()){
                commit(path,null,legacy);
                string before=legacy;
                for(int mask=0;mask<16;mask++)foreach(var limits in new[]{low,high,defaults}){
                    var v=new[]{mask&1,(mask>>1)&1,(mask>>2)&1,mask>>3,limits[4],limits[5],limits[6]};
                    ui.set(v);
                    if(ui.boxes[2].Enabled!=(v[1]==1) || ui.nums.Any(n=>n.Enabled!=(v[1]==1)))return 5;
                    commit(path,before,render(before,ui.values()));
                    before=load(path);
                    if(!read(before).SequenceEqual(v) || !before.Contains("Extra=9\r\n") || !before.Contains("; preserved\r\n"))return 6;
                }
                if(Directory.GetFiles(dir,"*.bak").Length!=48)return 7;
                try{commit(path,legacy,sample);return 8;}catch(Exception){if(load(path)!=before)return 9;}
                try{read(legacy+"Rapid=0\r\n");return 10;}catch(Exception){}
            }
        }finally{foreach(string f in Directory.GetFiles(dir))File.Delete(f);Directory.Delete(dir);}
        return 0;
    }
    [STAThread] static int Main(string[] args){
        try{
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            if(args.Length==1&&args[0]=="--check")return check();
            Application.Run(new Feel());return 0;
        }catch(Exception e){if(args.Length==0)MessageBox.Show(e.Message,"DIVA");return 1;}
    }
}
