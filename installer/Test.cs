using System;
using System.IO;
using System.Diagnostics;
using System.Threading;
class Test {
    static void Assert(bool ok){if(!ok)throw new Exception("Installer test failed");}
    [STAThread] static int Main(){
        Install.root=Path.Combine(Path.GetTempPath(),"ZoriDeskQA-"+Guid.NewGuid().ToString("N"));
        string dir=Path.Combine(Install.root,"Тест с пробелами"),exe=Path.Combine(dir,"ZoriDesk.exe");
        try{
            Directory.CreateDirectory(dir);
            Install.English=false;
            using(var wizard=new Wizard())using(var image=new System.Drawing.Bitmap(wizard.Width,wizard.Height)){
                wizard.ShowInTaskbar=false;wizard.Opacity=0;wizard.Show();wizard.Refresh();
                wizard.DrawToBitmap(image,new System.Drawing.Rectangle(0,0,image.Width,image.Height));
                image.Save(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"wizard.png"));
            }
            var other=Path.Combine(dir,"keep.txt");
            File.WriteAllText(other,"keep");bool blocked=false;
            try{Install.Apply(dir,false,false,false,"");}catch(InvalidOperationException){blocked=true;}
            Assert(blocked);File.Delete(other);
            Install.Apply(dir,true,true,true,"");
            Assert(Install.Active()==exe&&Install.Boot&&Install.Desktop);
            File.WriteAllText(other,"keep");
            string locked=Path.Combine(dir,"themes","Noir.css");
            using(var f=File.Open(locked,FileMode.Open,FileAccess.Read,FileShare.None)){
                blocked=false;
                try{Install.Apply(dir,false,false,false,"");}catch(IOException){blocked=true;}
                Assert(blocked&&Install.Active()==exe&&Install.Boot);
            }
            Install.Apply(dir,false,true,false,"");
            Assert(Install.Active()==exe&&Install.Boot&&!Install.Desktop);
            Install.Remove();Assert(!Install.Boot&&!File.Exists(exe)&&Install.Installed==""&&File.ReadAllText(other)=="keep");
            File.Delete(other);Directory.Delete(dir);
            string portable=Path.Combine(Install.root,"portable");
            Directory.CreateDirectory(Path.Combine(portable,"Data"));
            File.WriteAllText(Path.Combine(portable,"Data","settings.ini"),"demo");
            File.Copy(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"fixture","ZoriDesk.exe"),Path.Combine(portable,"ZoriDesk.exe"));
            using(var p=Process.Start(Path.Combine(portable,"ZoriDesk.exe"))){
                for(int i=0;i<100&&Install.Active()=="";i++)Thread.Sleep(50);
                Assert(Install.ImportDir()!="");
                Install.Apply(dir,false,false,false,Install.ImportDir());
                Assert(p.HasExited&&Install.Active()==exe);
            }
            Install.Remove();
            Assert(File.ReadAllText(Path.Combine(Install.root,"LocalApplicationData","ZoriDesk","settings.ini"))=="demo");
            Console.WriteLine("PASS: Unicode, nonempty destination, shortcuts, restart, locked file rollback, portable import, uninstall, kept user files");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
