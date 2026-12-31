using System.Windows.Forms;
using System.Reflection;
[assembly:AssemblyProduct("ZoriDesk")]
class Fixture {
    static void Main(){Application.Run(new Form{Text="ZoriDeskTestControl",ShowInTaskbar=false,Opacity=0});}
}
