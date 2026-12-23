using System;
using System.IO;
using System.Drawing;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using System.Diagnostics;
using System.Linq;

class Shoulders : Form {
    static readonly string Config=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"config.toml");
    static readonly string[] Keys4={"L1","L2","R1","R2"};
    static readonly string[] Names={"CROSS","SQUARE","CIRCLE","TRIANGLE"};
    static readonly string[] Glyphs={"×   叉","□   方块","○   圆圈","△   三角"};
    static readonly Regex Block=new Regex(@"(?m)^[ \t]*\[\[override\]\]\s*buttons\s*=\s*\[""(CROSS|SQUARE|CIRCLE|TRIANGLE)""\]\s*keys\s*=\s*\[""CONTROLLER_(L1|L2|R1|R2)""\]");
    static readonly Regex SettingFlag=new Regex(@"(?m)^enabled *= *(true|false)(?=[ \t]*(?:#.*)?\r?$)");
    string last;
    ComboBox[] pick=new ComboBox[4];
    CheckBox active=new CheckBox();
    Label hint;
    bool busy;
    static int[] ReadMap(string s) {
        int[] map={-1,-1,-1,-1};
        if (!s.Contains("ShoulderGuard.dll") || Block.Matches(s).Count!=4 || Regex.Matches(s,@"(?m)^[ \t]*\[\[override\]\]").Count!=4 || SettingFlag.Matches(s).Count!=1) throw new Exception("配置格式已更改，未覆盖文件。");
        foreach(Match m in Block.Matches(s)) map[Array.IndexOf(Keys4,m.Groups[2].Value)]=Array.IndexOf(Names,m.Groups[1].Value);
        if(map.Contains(-1)||map.Distinct().Count()!=4) throw new Exception("需要四个不同的音符。");
        return map;
    }
    static string Render(string original,int[] selections,bool on) {
        ReadMap(original);
        string s=SettingFlag.Replace(original,on?"enabled = true":"enabled = false");
        s=Block.Replace(s,delegate(Match m) {
            int i=Array.IndexOf(Keys4,m.Groups[2].Value);
            return m.Value.Replace(m.Groups[1].Value,Names[selections[i]]);
        });
        if(!ReadMap(s).SequenceEqual(selections)) throw new Exception("映射校验失败。");
        return s;
    }
    static void Commit(string path,string old,string s) {
        if(File.ReadAllText(path)!=old)throw new Exception("文件已被其他程序更改。请重新打开此工具。");
        string tmp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        File.WriteAllText(tmp,s,new UTF8Encoding(false));
        File.Replace(tmp,path,path+"."+DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+".bak");
    }
    Label Caption(string text,int x,int y,int width,int height,float sz,bool bold){
        Label l=new Label{Text=text,Left=x,Top=y,Width=width,Height=height,Font=new Font("Microsoft YaHei UI",sz,bold?FontStyle.Bold:FontStyle.Regular),ForeColor=Color.FromArgb(31,49,72),TextAlign=ContentAlignment.MiddleLeft};
        Controls.Add(l);return l;
    }
    void SetMap(int[] map) {
        busy=true; for(int i=0;i<4;i++)pick[i].SelectedIndex=map[i];busy=false;
    }
    Shoulders(){
        if(!File.Exists(Config)) throw new Exception("请将改键工具放到 MOAR MACROS 的 config.toml 旁边。");
        last=File.ReadAllText(Config);
        int[] map=ReadMap(last);
        Text="Project DIVA  ·  肩键设置";StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;
        Font=new Font("Microsoft YaHei UI",10);BackColor=Color.White;
        AutoScaleMode=AutoScaleMode.None; ClientSize=new Size(510,390);
        Caption("四肩键单押",26,18,240,42,17,true);
        Caption("选择已占用的音符时，两个肩键会自动交换。",28,60,465,31,10,false);
        active.Text="启用两插件";active.SetBounds(365,23,126,33);active.Checked=SettingFlag.Match(last).Groups[1].Value=="true";Controls.Add(active);
        for(int i=0;i<4;i++){
            int x=i<2?28:267,y=108+60*(i%2);
            Caption(Keys4[i],x,y,48,35,12,true);
            ComboBox c=pick[i]=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Font=new Font("Microsoft YaHei UI",12)};
            c.SetBounds(x+52,y,159,36);c.Items.AddRange(Glyphs);Controls.Add(c);c.SelectedIndex=map[i];
            int j=i;
            c.SelectedIndexChanged+=delegate{
                if(busy)return;
                int prior=map[j], next=c.SelectedIndex,other=Array.IndexOf(map,next);
                map[j]=next;map[other]=prior;SetMap(map);
            };
        }
        hint=Caption("退出游戏后保存。下次从 Steam 启动时生效。\n取消勾选将同时停用 MOAR MACROS 与本插件。",28,224,460,68,10,false);
        Button reset=new Button{Text="示例布局",FlatStyle=FlatStyle.Flat,BackColor=Color.White,ForeColor=Color.Teal};
        reset.SetBounds(28,312,176,48);Controls.Add(reset);
        reset.Click+=delegate{map=new int[]{0,1,2,3};SetMap(map);active.Checked=true;};
        Button save=new Button{Text="保存设置",FlatStyle=FlatStyle.Flat,BackColor=Color.FromArgb(0,111,117),ForeColor=Color.White};
        save.SetBounds(304,312,174,48);Controls.Add(save);
        save.Click+=delegate{
            try{
                if(Process.GetProcessesByName("DivaMegaMix").Length>0)throw new Exception("游戏正在运行。请先正常退出游戏再保存。");
                string s=Render(last,map,active.Checked);
                if(s!=last)Commit(Config,last,s);
                last=s;hint.Text=active.Checked?"已保存。下次启动游戏时使用这套单押键位。":"已停用单押。下次启动游戏时使用游戏原始绑定。";
            }catch(Exception e){MessageBox.Show(e.Message,Text);}
        };
    }
    [STAThread] static int Main(string[] args){
        try{
            if(args.Length==1 && args[0]=="--test"){
                string s=File.ReadAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"config.example.toml"));int n=0;
                for(int k=0;k<256;k++){
                    int[] a={k&3,(k>>2)&3,(k>>4)&3,k>>6};if(a.Distinct().Count()!=4)continue;
                    foreach(bool on in new bool[]{true,false}){
                        string t=Render(s,a,on);
                        if((SettingFlag.Match(t).Groups[1].Value=="true")!=on || !ReadMap(t).SequenceEqual(a))return 2;
                        n++;
                    }
                }
                string path=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"layout-test-"+Guid.NewGuid().ToString("N")+".toml");
                File.WriteAllText(path,s);string updated=Render(s,new int[]{3,2,1,0},false);Commit(path,s,updated);
                return (n==48 && File.ReadAllText(path)==updated)?0:3;
            }
            Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new Shoulders());return 0;
        }catch(Exception e){if(args.Length==0)MessageBox.Show(e.Message,"DIVA 肩键设置");return 1;}
    }
}
