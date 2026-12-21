using System;
using System.IO;
using System.Drawing;
using System.Reflection;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

[assembly: AssemblyTitle("Abyss")]
[assembly: AssemblyProduct("Abyss – Край Бездны")]
[assembly: AssemblyVersion("1.1.0.0")]

static class Entry {
    public static bool Test;
    public static readonly string Root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"AbyssFieldnotes");
    public static byte[] Resource(string name) {
        using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
        using(var m=new MemoryStream()) {s.CopyTo(m);return m.ToArray();}
    }
    [System.Runtime.InteropServices.DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread] static void Main(string[] args) {
        Test=args.Length==1 && args[0]=="--self-test";
        if(Test) Environment.ExitCode=2;
        AppDomain.CurrentDomain.AssemblyResolve+=(o,e)=>{
            var n=new AssemblyName(e.Name).Name;
            if(n=="Microsoft.Web.WebView2.Core" || n=="Microsoft.Web.WebView2.WinForms")
                return Assembly.Load(Resource(n+".dll"));
            return null;
        };
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        if(args.Length==1 && args[0]=="--licenses") {
            var text=System.Text.Encoding.UTF8.GetString(Resource("LICENSE.txt"))+"\r\n\r\n"+
                     System.Text.Encoding.UTF8.GetString(Resource("NOTICE.txt"));
            var form=new Form {Text="Abyss — WebView2",Width=800,Height=650};
            form.Controls.Add(new TextBox {Text=text.Replace("\r\n","\n").Replace("\n","\r\n"),
                ReadOnly=true,Multiline=true,ScrollBars=ScrollBars.Vertical,Dock=DockStyle.Fill});
            Application.Run(form);
            return;
        }
        try {Run();} catch(Exception e){ Fail(e); }
    }
    [System.Runtime.CompilerServices.MethodImpl(System.Runtime.CompilerServices.MethodImplOptions.NoInlining)]
    static void Run(){ Application.Run(new GameWindow()); }
    public static void Fail(Exception e) {
        Environment.ExitCode=1;
        if(Test) File.WriteAllText(Path.Combine(Path.GetTempPath(),"Abyss-test-error.txt"),e.ToString());
        else MessageBox.Show("Не удалось запустить игру. Проверьте установку Microsoft Edge WebView2 Runtime.\n\n"+e.Message,"Abyss",MessageBoxButtons.OK,MessageBoxIcon.Error);
    }
}
sealed class GameWindow:Form {
    WebView2 view;
    FormWindowState previous;
    Rectangle original;
    const string Home="https://abyss.invalid/";
    readonly string folder=Path.Combine(Entry.Root,"Runtime","1.0.4402.50");
    public GameWindow(){
        Text="Abyss — Край Бездны";
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        BackColor=Color.FromArgb(17,41,43);
        StartPosition=FormStartPosition.CenterScreen;
        var area=Screen.PrimaryScreen.WorkingArea;
        ClientSize=new Size(Math.Min(1280,area.Width-60),Math.Min(800,area.Height-90));
        MinimumSize=new Size(800,530);
        if(Entry.Test) {ShowInTaskbar=false;Opacity=0;}
        Shown+=OpenGame;
    }
    void Full(bool full){
        if(full==(FormBorderStyle==FormBorderStyle.None))return;
        if(full){
            previous=WindowState;
            var bounds=Screen.FromControl(this).Bounds;
            WindowState=FormWindowState.Normal; original=Bounds;
            FormBorderStyle=FormBorderStyle.None;Bounds=bounds;
        }else{
            FormBorderStyle=FormBorderStyle.Sizable;Bounds=original;WindowState=previous;
        }
    }
    async void OpenGame(object sender,EventArgs args){
        try {
            Directory.CreateDirectory(folder);
            var path=Path.Combine(folder,"WebView2Loader.dll");
            var bytes=Entry.Resource("WebView2Loader.dll");
            if(!File.Exists(path)||!System.Linq.Enumerable.SequenceEqual(File.ReadAllBytes(path),bytes))File.WriteAllBytes(path,bytes);
            CoreWebView2Environment.SetLoaderDllFolderPath(folder);
            var env=await CoreWebView2Environment.CreateAsync(null,Path.Combine(Entry.Root,"Profile"));
            if(IsDisposed)return;
            view=new WebView2{Dock=DockStyle.Fill,DefaultBackgroundColor=BackColor};
            Controls.Add(view);
            await view.EnsureCoreWebView2Async(env);
            var core=view.CoreWebView2;
            core.Settings.AreDevToolsEnabled=false;
            core.Settings.AreDefaultContextMenusEnabled=false;
            core.Settings.IsStatusBarEnabled=false;
            core.Settings.IsZoomControlEnabled=false;
            core.Settings.AreBrowserAcceleratorKeysEnabled=false;
            core.Settings.AreHostObjectsAllowed=false;
            core.Settings.IsWebMessageEnabled=false;
            core.NewWindowRequested+=(o,e)=>e.Handled=true;
            core.NavigationStarting+=(o,e)=>e.Cancel=e.Uri!=Home;
            core.ContainsFullScreenElementChanged+=(o,e)=>Full(core.ContainsFullScreenElement);
            core.AddWebResourceRequestedFilter("*",CoreWebView2WebResourceContext.All);
            core.WebResourceRequested+=(o,e)=>{
                bool home=e.Request.Uri==Home;
                e.Response=env.CreateWebResourceResponse(home?new MemoryStream(Entry.Resource("Game")):null,home?200:404,home?"OK":"Not Found","Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nContent-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:");
            };
            core.NavigationCompleted+=async(o,e)=>{
                try {
                    if(!e.IsSuccess)throw new Exception(e.WebErrorStatus.ToString());
                    view.Focus();
                    if(Entry.Test){
                        string result=await core.ExecuteScriptAsync(@"(()=>{
                            if(!document.querySelector('#panel .primary'))return 'menu';
                            cameraLock=()=>{};start();update(.016);draw(1);
                            if(state!=='fight'||foes.length<4||loot.length!==36||!frame||unlocked)return 'combat';
                            openBag();if(state!=='pack')return 'inventory';showPage(1);showPage(2);openBag();toggle();if(!document.querySelector('#bindings'))return 'pause';toggle();
                            for(let i=0;i<needed;i++){if(i)spawn();for(let u of foes)damage(u,1e6);update(.01)}
                            draw(2);return unlocked&&cleared===needed;
                        })()");
                        if(result!="true")throw new Exception("Self-test: "+result);
                        Environment.ExitCode=0;Close();
                    }
                }catch(Exception ex){Entry.Fail(ex);Close();}
            };
            core.Navigate(Home);
        }catch(Exception ex){Entry.Fail(ex);Close();}
    }
}


