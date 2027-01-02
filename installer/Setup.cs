using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Diagnostics;
using System.Threading;
using System.Drawing;
using System.Windows.Forms;
using System.Reflection;
using System.Runtime.InteropServices;
using Microsoft.Win32;
using System.Collections.Generic;
using System.Security.Cryptography;
[assembly: AssemblyProduct("ZoriDesk Setup")]
[assembly: AssemblyTitle("ZoriDesk")]
[assembly: AssemblyVersion(Build.Version)]

static class Install {
    const string exe="ZoriDesk.exe", helper="ZoriDesk Maintenance.exe";
    const string marker="ZoriDesk • Start at sign-in";
    const string linkName="ZoriDesk.lnk";
    static readonly string self=Assembly.GetExecutingAssembly().Location;
    internal static readonly string version=Build.Version;
    static readonly string[] profileFiles={"settings.ini","settings.ini.grid","settings.ini.launcher.png","settings.ini.productivity","theme.css","pins.dat"};
    static readonly string[] links={"ZoriDesk.lnk","ZoriDesk Settings.lnk"};
#if QA
    internal static string root;
    static string key { get { return @"Software\ZoriDeskTests\"+Path.GetFileName(root); } }
    static string Folder(Environment.SpecialFolder f){return Path.Combine(root,f.ToString());}
    const string control="ZoriDeskTestControl";
#else
    const string key=@"Software\Microsoft\Windows\CurrentVersion\Uninstall\ZoriDesk";
    static string Folder(Environment.SpecialFolder f){return Environment.GetFolderPath(f,Environment.SpecialFolderOption.Create);}
    const string control="ZoriDeskControl";
#endif
    static string Local {get{return Folder(Environment.SpecialFolder.LocalApplicationData);}}
    static string Profile {get{return Path.Combine(Local,"ZoriDesk");}}
    static string startup {get{return Path.Combine(Folder(Environment.SpecialFolder.Startup),linkName);}}
    static string desktop {get{return Path.Combine(Folder(Environment.SpecialFolder.DesktopDirectory),linkName);}}
    static string menu {get{return Path.Combine(Folder(Environment.SpecialFolder.Programs),"ZoriDesk");}}
    static string Read(string name){
        using(var k=Registry.CurrentUser.OpenSubKey(key))return k==null?"":k.GetValue(name,"") as string??"";
    }
    internal static string Installed {get{return Read("InstallLocation");}}
    internal static string DefaultDir {get{return Installed!=""?Installed:Path.Combine(Local,@"Programs\ZoriDesk");}}
    internal static bool English=System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName!="ru";
    internal static string T(string ru,string en){return English?en:ru;}
    static bool Same(string a,string b){return string.Equals(a,b,StringComparison.OrdinalIgnoreCase);}
    static void Require(bool ok,string message){if(!ok)throw new InvalidOperationException(message);}
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls,string title);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint id);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h,int msg,IntPtr w,IntPtr l);
    static Process Running(out IntPtr h){
        #if QA
        h=FindWindow(null,control);
#else
        h=FindWindow(control,null);
#endif
        if(h==IntPtr.Zero)return null;
        uint id;GetWindowThreadProcessId(h,out id);
        var p=Process.GetProcessById((int)id);
        Require(Same(Path.GetFileName(p.MainModule.FileName),exe)&&p.MainModule.FileVersionInfo.ProductName=="ZoriDesk",
            T("Не удалось проверить запущенную копию.","Cannot identify the running copy."));
        return p;
    }
    internal static string Active(){
        IntPtr h;using(var p=Running(out h))return p==null?"":p.MainModule.FileName;
    }
    internal static string ImportDir(){
        var active=Active();if(active=="")return "";
        var data=Path.Combine(Path.GetDirectoryName(active),"Data");
        return File.Exists(Path.Combine(data,"settings.ini"))&&!profileFiles.Any(n=>File.Exists(Path.Combine(Profile,n)))?data:"";
    }
    static void Stop(string active){
        IntPtr h;using(var p=Running(out h)){
            if(p==null)return;
            Require(Same(p.MainModule.FileName,active)&&PostMessage(h,0x10,IntPtr.Zero,IntPtr.Zero)&&p.WaitForExit(10000),
                T("ZoriDesk ещё работает. Закройте открытые меню и повторите.","ZoriDesk is busy. Close its menus and try again."));
        }
        // The taskbar guard exits after its parent. Never terminate either process.
        for(int i=0;i<60;i++){
            try{using(File.Open(active,FileMode.Open,FileAccess.Read,FileShare.None))return;}
            catch(IOException){Thread.Sleep(75);}
        }
    }
    static void Launch(string path){
        using(var p=Process.Start(new ProcessStartInfo(path){WorkingDirectory=Path.GetDirectoryName(path),UseShellExecute=false})){
            for(int i=0;i<100;i++){
                if(p.HasExited)throw new IOException(T("Не удалось запустить ZoriDesk.","ZoriDesk could not start."));
                if(Same(Active(),path)){Thread.Sleep(450);if(!p.HasExited)return;}
                Thread.Sleep(100);
            }
            throw new IOException(T("Запуск занял слишком много времени.","Startup timed out."));
        }
    }
    static dynamic Shortcut(string file){
        dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));return shell.CreateShortcut(file);
    }
    static bool Own(string file,string target,bool boot){
        if(!File.Exists(file)||(File.GetAttributes(file)&FileAttributes.ReparsePoint)!=0)return false;
        dynamic l=Shortcut(file);
        return boot? (string)l.Description==marker&&(string)l.Arguments==""&&(target==""||Same((string)l.TargetPath,target))
                   : Same((string)l.TargetPath,target)&&(string)l.Description=="ZoriDesk";
    }
    internal static bool Boot {get{return Own(startup,"",true);}}
    internal static bool CanBoot {get{return !File.Exists(startup)||Boot;}}
    internal static bool Desktop {get{return Own(desktop,Path.Combine(DefaultDir,exe),false);}}
    static string Hash(string path){
        using(var sha=SHA256.Create())using(var f=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(f));
    }
    static void Register(string dir,string v){
        using(var k=Registry.CurrentUser.CreateSubKey(key)){
            k.SetValue("DisplayName","ZoriDesk");k.SetValue("Publisher","Melio1338");
            k.SetValue("DisplayVersion",v);k.SetValue("InstallLocation",dir);
            k.SetValue("DisplayIcon",Path.Combine(dir,exe));
            k.SetValue("UninstallString","\""+Path.Combine(dir,helper)+"\" /remove");
            k.SetValue("NoModify",1);k.SetValue("NoRepair",1);
        }
    }
    static void Plain(string path){
        if(File.Exists(path)||Directory.Exists(path))
            Require((File.GetAttributes(path)&FileAttributes.ReparsePoint)==0,T("Ссылка вместо файла или папки: ","Unexpected link: ")+path);
    }
    static string Validate(string input){
        Require(Path.IsPathRooted(input)&&input.Length>=3&&input[1]==':'&&input[2]=='\\',T("Выберите локальную папку.","Choose a local folder."));
        string dir=Path.GetFullPath(input).TrimEnd('\\');
        Require(dir.Length>3&&dir.Length<190&&!Same(dir,Profile)&&!dir.StartsWith(Profile+"\\",StringComparison.OrdinalIgnoreCase),
            T("Выберите отдельную папку для программы.","Choose a dedicated application folder."));
        Plain(dir);
        Require(!Same(dir,Path.GetDirectoryName(self)),T("Запустите установщик из другой папки.","Run the installer from another directory."));
        if(Installed==""){
            Require(!Directory.Exists(dir)||!Directory.EnumerateFileSystemEntries(dir).Any(),
                T("Для первой установки нужна пустая папка. Portable останется на месте.","Choose an empty folder. Your portable copy stays in place."));
        }else{
            Require(Same(dir,Installed),T("Обновите программу в прежней папке.","Update in the existing folder."));
            Require(new Version(version)>=new Version(Read("DisplayVersion")),T("Уже установлена более новая версия.","A newer version is installed."));
        }
        return dir;
    }
    sealed class Changes {
        readonly Stack<Action> undo=new Stack<Action>();
        readonly List<string> garbage=new List<string>();
        public void Put(string path,Action<string> writer){
            Directory.CreateDirectory(Path.GetDirectoryName(path));Plain(path);
            string tmp=path+"."+Guid.NewGuid().ToString("N")+Path.GetExtension(path);
            garbage.Add(tmp);
            if(writer!=null)writer(tmp);
            if(File.Exists(path)){
                var backup=tmp+".old";File.Move(path,backup);
                undo.Push(()=>File.Move(backup,path));garbage.Add(backup);
            }
            if(writer!=null){File.Move(tmp,path);undo.Push(()=>File.Delete(path));}
        }
        public void Link(string path,string target,string args,bool enabled,bool boot){
            if(File.Exists(path)&&!Own(path,boot?"":target,boot))return;
            if(!enabled){if(File.Exists(path))Put(path,null);return;}
            Put(path,tmp=>{
                dynamic l=Shortcut(tmp);l.TargetPath=target;l.Arguments=args;
                l.WorkingDirectory=Path.GetDirectoryName(target);
                l.Description=boot?marker:"ZoriDesk";l.Save();
            });
        }
        public void Finish(bool rollback){
            bool safe=true;
            if(rollback)while(undo.Count>0)try{undo.Pop()();}catch{safe=false;}
            if(safe)foreach(var file in garbage)try{File.Delete(file);}catch{}
            Require(safe,T("Не все файлы восстановлены. Резервные копии .old оставлены на месте.","Rollback incomplete. Backup .old files were retained."));
        }
    }
    static ZipArchive Payload(){
        return new ZipArchive(Assembly.GetExecutingAssembly().GetManifestResourceStream("payload"),ZipArchiveMode.Read);
    }
    internal static void Apply(string input,bool desk,bool boot,bool start,string data){
        string dir=Validate(input),target=Path.Combine(dir,exe),previous=Read("DisplayVersion");
        string active=Active();
        bool stopped=false,registered=false,started=false;
        var change=new Changes();
        try{
            Directory.CreateDirectory(dir);
            using(var zip=Payload()){
                if(data!="")Require(Same(data,ImportDir()),T("Источник профиля изменился.","Profile source changed."));
                if(active!=""){Stop(active);stopped=true;}
                if(data!=""){
                    Plain(data);Plain(Profile);
                    foreach(string n in profileFiles){
                        var src=Path.Combine(data,n);var dst=Path.Combine(Profile,n);
                        if(File.Exists(src)&&!File.Exists(dst)){Plain(src);change.Put(dst,tmp=>File.Copy(src,tmp));}
                    }
                }
                foreach(var entry in zip.Entries){
                    var path=Path.Combine(dir,entry.FullName);
                    Plain(Path.GetDirectoryName(path));
                    change.Put(path,tmp=>entry.ExtractToFile(tmp));
                }
                change.Put(Path.Combine(dir,helper),tmp=>File.Copy(self,tmp));
            }
            change.Link(Path.Combine(menu,links[0]),target,"",true,false);
            change.Link(Path.Combine(menu,links[1]),target,"--settings",true,false);
            change.Link(desktop,target,"",desk,false);
            if(CanBoot)change.Link(startup,target,"",boot,true);
            registered=true;Register(dir,version);
            if(start||stopped){started=true;Launch(target);}
        }catch{
            if(started&&Same(Active(),target))Stop(target);
            change.Finish(true);
            if(registered){if(previous=="")Registry.CurrentUser.DeleteSubKey(key,false);else Register(dir,previous);}
            if(stopped&&Active()==""&&File.Exists(active))Launch(active);
            throw;
        }
        change.Finish(false);
    }

    internal static void Remove(){
        var dir=Installed;
        if(dir=="")return;
        var target=Path.Combine(dir,exe);var tool=Path.Combine(dir,helper);
        Plain(dir);Plain(tool);
        Require(Hash(self)==Hash(tool),T("Версия изменилась. Повторите удаление.","Version changed. Restart uninstall."));
        string active=Active();bool stopped=Same(active,target);
        var change=new Changes();
        try{
            if(stopped)Stop(target);
            using(var zip=Payload())foreach(var entry in zip.Entries){
                var path=Path.Combine(dir,entry.FullName);
                Plain(Path.GetDirectoryName(path));Plain(path);
                if(!File.Exists(path))continue;
                using(var sha=SHA256.Create())using(var stream=entry.Open())
                    if(Hash(path)==BitConverter.ToString(sha.ComputeHash(stream)))change.Put(path,null);
            }
            foreach(string p in links.Select(n=>Path.Combine(menu,n)).Concat(new[]{desktop,startup}))
                if(Own(p,target,p==startup))change.Put(p,null);
            change.Put(tool,null);
            Registry.CurrentUser.DeleteSubKey(key,false);
        }catch{
            change.Finish(true);
            if(stopped&&Active()=="")Launch(target);
            throw;
        }
        change.Finish(false);
        foreach(var d in new[]{menu,Path.Combine(dir,"licenses"),Path.Combine(dir,"themes"),dir})
            try{if(Directory.Exists(d)&&!Directory.EnumerateFileSystemEntries(d).Any())Directory.Delete(d);}catch(IOException){}
    }
}
sealed class Wizard : Form {
    TextBox path=new TextBox();
    CheckBox desk=new CheckBox(),boot=new CheckBox(),run=new CheckBox(),migrate=new CheckBox();
    Button go=new Button(),browse=new Button();
    Label status=new Label();
    string source;
    bool busy=false;
    static string T(string ru,string en){return Install.T(ru,en);}
    readonly Panel sheet=new Panel();
    readonly Color card=Color.FromArgb(33,36,49),muted=Color.FromArgb(184,191,211),accent=Color.FromArgb(186,174,255);
    float dpi;
    int S(int n){return (int)Math.Round(n*dpi);}
    TControl Add<TControl>(TControl c,string text,int x,int y,int w,int h) where TControl:Control {
        c.Text=text;c.SetBounds(S(x),S(y),S(w),S(h));c.TabIndex=sheet.Controls.Count;
        sheet.Controls.Add(c);return c;
    }
    Label Caption(string text,int x,int y,int w,int h,float size,Color ink,bool bold){
        var c=Add(new Label(),text,x,y,w,h);
        c.Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular);
        c.TextAlign=ContentAlignment.MiddleLeft;c.ForeColor=ink;c.BackColor=Color.Transparent;c.UseMnemonic=false;
        return c;
    }
    void Style(Button b,Color color){
        b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;b.BackColor=color;b.Cursor=Cursors.Hand;
        b.FlatAppearance.MouseOverBackColor=ControlPaint.Light(color,.12f);
    }
    void Option(CheckBox c,string text,int y,bool selected){
        Add(c,text,46,y,502,31);c.Checked=selected;c.BackColor=card;c.Cursor=Cursors.Hand;
        c.FlatStyle=FlatStyle.Flat;c.Padding=new Padding(0,0,0,0);
    }
    void Block(Graphics g,int x,int y,int w,int h,int radius,Color color){
        using(var path=new System.Drawing.Drawing2D.GraphicsPath())
        using(var brush=new SolidBrush(color)){
            int d=S(radius*2);
            path.AddArc(S(x),S(y),d,d,180,90);path.AddArc(S(x+w)-d,S(y),d,d,270,90);
            path.AddArc(S(x+w)-d,S(y+h)-d,d,d,0,90);path.AddArc(S(x),S(y+h)-d,d,d,90,90);
            path.CloseFigure();g.FillPath(brush,path);
        }
    }
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr hwnd,int attr,ref int value,int size);
    public Wizard(){
        bool update=Install.Installed!="",running=Install.Active()!="";
        source=Install.ImportDir();
        AutoScaleMode=AutoScaleMode.None;
        Font=new Font("Segoe UI",10);BackColor=Color.FromArgb(17,19,28);ForeColor=Color.FromArgb(244,245,253);
        Text=update?T("Обновление ZoriDesk","Update ZoriDesk"):T("Установка ZoriDesk","Install ZoriDesk");
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        using(var g=CreateGraphics())dpi=g.DpiX/96f;
        int dark=1;DwmSetWindowAttribute(Handle,20,ref dark,sizeof(int));
        int extra=source==""?0:31;
        var area=Screen.FromControl(this).WorkingArea;
        AutoScroll=true;
        sheet.Size=new Size(S(600),S(480+extra));
        ClientSize=new Size(Math.Min(sheet.Width+(sheet.Height>area.Height-S(52)?SystemInformation.VerticalScrollBarWidth:0),area.Width-S(18)),Math.Min(sheet.Height,area.Height-S(52)));
        Controls.Add(sheet);
        var secondary=Color.FromArgb(57,61,81);
        sheet.Paint+=(o,e)=>{
            var g=e.Graphics;g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
            Block(g,28,24,52,52,15,accent);
            Block(g,440,34,132,31,15,Color.FromArgb(47,43,71));
            Block(g,28,97,544,125,16,card);
            Block(g,45,138,update?510:394,37,8,BackColor);
            Block(g,28,235,544,144+extra,16,card);
        };
        Caption("Z",29,23,50,51,21,BackColor,true).TextAlign=ContentAlignment.MiddleCenter;
        Caption("ZoriDesk",94,15,320,40,20,ForeColor,true);
        Caption(update?T("Обновление приложения","Application update"):T("Установка для текущего пользователя","Install for this user"),96,53,335,25,10,muted,false);
        Caption("v"+new Version(Install.version).ToString(3)+"   BETA",440,34,132,31,10,accent,true).TextAlign=ContentAlignment.MiddleCenter;
        var location=T("Папка установки","Installation folder");
        Caption(location,44,104,500,32,11,ForeColor,true);
        path.BorderStyle=BorderStyle.None;path.BackColor=BackColor;path.ForeColor=ForeColor;path.AccessibleName=location;
        Add(path,Install.DefaultDir,55,147,update?490:374,22);path.ReadOnly=update;
        Add(browse,T("Обзор…","Browse…"),449,138,106,37);Style(browse,secondary);browse.Visible=!update;
        browse.Click+=(o,e)=>{using(var d=new FolderBrowserDialog()){
            d.Description=T("Выберите родительскую папку для ZoriDesk","Choose a parent folder for ZoriDesk");
            if(d.ShowDialog(this)==DialogResult.OK)path.Text=String.Equals(Path.GetFileName(d.SelectedPath),"ZoriDesk",StringComparison.OrdinalIgnoreCase)?d.SelectedPath:Path.Combine(d.SelectedPath,"ZoriDesk");
        }};
        Caption(update?T("Папка и личные настройки сохранятся.","Your folder and preferences will be preserved."):T("Выберите пустую папку или укажите путь к новой.","Choose an empty folder or enter a new folder path."),44,179,508,32,9.5f,muted,false);
        Caption(T("Параметры","Options"),44,242,500,30,11,ForeColor,true);
        Option(desk,T("Ярлык на рабочем столе","Desktop shortcut"),273,Install.Desktop);
        Option(boot,T("Запускать при входе в Windows","Start at sign-in"),304,Install.Boot);boot.Enabled=Install.CanBoot;
        Option(run,T("Запустить после установки","Launch when finished"),335,true);run.Visible=!running;
        if(running)Caption(T("ZoriDesk перезапустится автоматически.","ZoriDesk will restart automatically."),44,335,510,31,10,accent,false);
        Option(migrate,T("Скопировать настройки из запущенной Portable","Copy settings from the running portable version"),366,source!="");migrate.Visible=source!="";
        status=Caption(running?T("Другие приложения останутся открыты.","Your other apps will stay open."):T("Только для вашей учётной записи Windows.","Only for your Windows account."),28,398+extra,241,61,9.5f,muted,false);
        var progress=Add(new ProgressBar(),"",28,389+extra,544,4);progress.Style=ProgressBarStyle.Marquee;progress.Visible=false;
        var cancel=Add(new Button(),T("Отмена","Cancel"),280,406+extra,108,45);Style(cancel,secondary);cancel.Click+=(o,e)=>Close();
        Add(go,update?T("Обновить","Update"):T("Установить","Install"),400,406+extra,172,45);
        Style(go,accent);go.ForeColor=BackColor;go.Font=new Font(Font,FontStyle.Bold);
        AcceptButton=go;CancelButton=cancel;
        FormClosing+=(o,e)=>{e.Cancel=busy;};
        go.Click+=async(o,e)=>{
            if(busy)return;
            bool done=false;
            string dir=path.Text.Trim(),data=migrate.Checked?source:"";
            bool desktop=desk.Checked,start=run.Checked,auto=boot.Checked;
            busy=true;Enabled=false;UseWaitCursor=true;progress.Visible=true;
            status.Text=update?T("Обновление…","Updating…"):T("Установка…","Installing…");
            try{
                await System.Threading.Tasks.Task.Run(()=>Install.Apply(dir,desktop,auto,start,data));
                done=true;
            }catch(Exception ex){
                status.Text=T("Установка не завершена.","Installation did not finish.");
                MessageBox.Show(this,ex.Message,"ZoriDesk",MessageBoxButtons.OK,MessageBoxIcon.Warning);
            }finally{busy=false;UseWaitCursor=false;Enabled=true;progress.Visible=false;}
            if(done)Close();
        };
    }
    protected override void OnShown(EventArgs e){
        base.OnShown(e);go.Focus();
    }
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread] static int Main(string[] args){
        SetProcessDPIAware();Application.EnableVisualStyles();
        try{
            if((args.Length==1&&args[0]=="/remove")||(args.Length==0&&Path.GetFileName(Application.ExecutablePath)=="ZoriDesk Maintenance.exe")){
                if(MessageBox.Show(T("Удалить ZoriDesk? Личные настройки останутся на компьютере.","Uninstall ZoriDesk? Your settings will be kept."),"ZoriDesk",MessageBoxButtons.YesNo)!=DialogResult.Yes)return 0;
                var tmp=Path.Combine(Path.GetTempPath(),"ZoriDesk-"+Guid.NewGuid().ToString("N")+".exe");
                File.Copy(Application.ExecutablePath,tmp);
                Process.Start(new ProcessStartInfo(tmp,"/cleanup "+Process.GetCurrentProcess().Id){UseShellExecute=false});
                return 0;
            }
            bool remove=args.Length==2&&args[0]=="/cleanup";
            if(remove){
                try{using(var p=Process.GetProcessById(int.Parse(args[1])))if(!p.WaitForExit(5000))return 2;}catch(ArgumentException){}
            }
            bool created;
            using(var gate=new Mutex(true,@"Local\ZoriDesk.Setup",out created)){
                if(!created){MessageBox.Show(T("Мастер уже открыт.","Setup is already open."));return 1;}
                if(remove){Install.Remove();MessageBox.Show(T("ZoriDesk удалён. Настройки сохранены.","ZoriDesk removed. Settings kept."),"ZoriDesk");}
                else Application.Run(new Wizard());
            }
            return 0;
        }catch(Exception ex){MessageBox.Show(ex.Message,"ZoriDesk",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
    }
}
