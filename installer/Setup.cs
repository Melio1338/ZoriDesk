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
    TControl Add<TControl>(TControl c,string text,int x,int y,int w,int h) where TControl:Control {
        c.Text=text;c.SetBounds(x,y,w,h);Controls.Add(c);return c;
    }
    void Style(Button b,Color color){
        b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;b.BackColor=color;b.Cursor=Cursors.Hand;
    }
    public Wizard(){
        bool update=Install.Installed!="";
        source=Install.ImportDir();
        AutoScaleDimensions=new SizeF(96,96);AutoScaleMode=AutoScaleMode.Dpi;
        Font=new Font("Segoe UI",10);BackColor=Color.FromArgb(24,26,39);ForeColor=Color.White;
        Text="ZoriDesk Setup";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        ClientSize=new Size(586,462);
        var accent=Color.FromArgb(150,232,209);
        var title=Add(new Label(),"ZoriDesk",30,20,306,52);title.Font=new Font("Segoe UI",23,FontStyle.Bold);
        var tag=Add(new Label(),"v"+new Version(Install.version).ToString(3)+"   BETA",366,25,187,40);
        tag.ForeColor=accent;tag.TextAlign=ContentAlignment.MiddleRight;
        Add(new Label(),update?T("Обновление · настройки сохранятся","Update · settings will be preserved"):T("Установка для текущего пользователя","Install for the current user"),32,79,515,28);
        Add(path,Install.DefaultDir,34,114,401,30);path.ReadOnly=update;
        Add(browse,T("Обзор…","Browse…"),445,110,107,35);Style(browse,Color.FromArgb(57,62,86));browse.Enabled=!update;
        browse.Click+=(o,e)=>{using(var d=new FolderBrowserDialog()){
            d.Description=T("Выберите родительскую папку для ZoriDesk","Choose a parent folder for ZoriDesk");
            if(d.ShowDialog(this)==DialogResult.OK)path.Text=String.Equals(Path.GetFileName(d.SelectedPath),"ZoriDesk",StringComparison.OrdinalIgnoreCase)?d.SelectedPath:Path.Combine(d.SelectedPath,"ZoriDesk");
        }};
        Add(desk,T("Ярлык на рабочем столе","Desktop shortcut"),34,165,515,30);desk.Checked=Install.Desktop;
        Add(boot,T("Запускать при входе в Windows","Start at sign-in"),34,200,515,30);boot.Checked=Install.Boot;boot.Enabled=Install.CanBoot;
        Add(run,T("Запустить после установки","Launch when finished"),34,235,515,30);run.Checked=true;run.Enabled=Install.Active()=="";
        Add(migrate,T("Скопировать настройки из запущенной Portable","Copy settings from the running portable version"),34,270,515,30);migrate.Visible=source!="";migrate.Checked=source!="";
        Add(status,T("Если ZoriDesk работает, мастер перезапустит его автоматически. Программы и документы останутся открыты.","If ZoriDesk is running, setup will restart it automatically. Your apps and documents stay open."),33,311,520,65);
        status.ForeColor=Color.FromArgb(192,200,225);
        var cancel=Add(new Button(),T("Отмена","Cancel"),212,387,132,45);Style(cancel,Color.FromArgb(57,62,86));cancel.Click+=(o,e)=>Close();
        Add(go,update?T("Обновить","Update"):T("Установить","Install"),355,387,196,45);
        Style(go,accent);go.ForeColor=BackColor;go.Font=new Font(Font,FontStyle.Bold);
        AcceptButton=go;CancelButton=cancel;
        FormClosing+=(o,e)=>{e.Cancel=busy;};
        go.Click+=async(o,e)=>{
            if(busy)return;
            bool done=false;
            string dir=path.Text.Trim(),data=migrate.Checked?source:"";
            bool desktop=desk.Checked,start=run.Checked,auto=boot.Checked;
            busy=true;Enabled=false;UseWaitCursor=true;
            status.Text=T("Установка…","Installing…");
            try{
                await System.Threading.Tasks.Task.Run(()=>Install.Apply(dir,desktop,auto,start,data));
                done=true;
            }catch(Exception ex){
                status.Text=T("Установка не завершена.","Installation did not finish.");
                MessageBox.Show(this,ex.Message,"ZoriDesk",MessageBoxButtons.OK,MessageBoxIcon.Warning);
            }finally{busy=false;UseWaitCursor=false;Enabled=true;}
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
