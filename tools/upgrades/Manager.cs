using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Net;
using System.Linq;
using System.Threading;
using System.Diagnostics;
using System.Collections.Generic;

static partial class Manager {
    const string Title="B3 Upgrades 03.1";
    static bool changed;
    static Label status;
    static bool Ask(string msg){return MessageBox.Show(msg,Title,MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes;}
    static void Note(string s){MessageBox.Show(s,Title,MessageBoxButtons.OK,MessageBoxIcon.Information);}
    static void Idle(){
        foreach(string name in new[]{"native_play","Burnout3Launcher"}) {
            if(Process.GetProcessesByName(name).Length!=0)throw new IOException("Close the game and B3N launcher before changing files.");
        }
    }
    static void Game(){
        string bin=Under(Root,"bin");
        Environment.SetEnvironmentVariable("B3PORT_USER_DIR",Data);
        Environment.SetEnvironmentVariable("B3NATIVE_SAVES_ROOT",null);
        Environment.SetEnvironmentVariable("B3_HDR","1");
        Environment.SetEnvironmentVariable("B3_TRACK_640","0");
        Environment.SetEnvironmentVariable("B3_TRACK_FORCE_PACKET","0");
        Process.Start(new ProcessStartInfo(Under(bin,"Burnout3Launcher.exe")){WorkingDirectory=bin,UseShellExecute=false});
    }
    static void Check(bool manual,string local) {
        var c=Latest();
        if(c==null){
            Last=DateTime.UtcNow.Ticks;SaveOptions();
            if(manual) Note("No newer compatible build found on "+Repo+".");
            return;
        }
        if((manual||!Automatic)&&!Ask("Install verified build "+c.Number+" from "+Repo+"?\n\nSettings and saves stay in place. A backup will be kept.")){
            Last=DateTime.UtcNow.Ticks;SaveOptions();return;
        }
        if(String.IsNullOrEmpty(c.Hash))throw new InvalidDataException("GitHub provided no SHA-256. Update skipped.");
        if(local!=null&&new FileInfo(local).Length>160L*1048576)throw new InvalidDataException("Archive too large");
        var files=Verify(local==null?Download(c):File.ReadAllBytes(local),c);
        Install(files);
        changed=true;
        Last=DateTime.UtcNow.Ticks;SaveOptions();
        if(manual)Note("Installed build "+c.Number+". The updated launcher will open now.");
    }
    static void Migrate(string root,bool saves) {
        Idle();
        string from=Under(root,"bin/appdata/native");
        if(!Directory.Exists(from)||String.Equals(Path.GetFullPath(from),Path.GetFullPath(Data),StringComparison.OrdinalIgnoreCase))throw new IOException("Select a different portable build folder containing Play.cmd.");
        if(!Ask((saves?"Copy portable save cards? Matching slots will be overwritten.":"Import settings and bindings? Only use a trusted installation. No save cards will be imported.")+"\n\n"+root+"\n\nExisting files will be backed up."))return;
        Restore(Capture(from,saves),saves);
        Note(saves?"Portable saves copied.":"Settings imported.");
    }
    static void FirstRun(){
        string marker=Under(Data,"migration.done");
        if(File.Exists(marker))return;
        if(!File.Exists(Under(Data,Pc))){
            var parent=Directory.GetParent(Root);
            if(parent!=null){
                var old=parent.GetDirectories().Where(x=>(x.Attributes&FileAttributes.ReparsePoint)==0&&
                    File.Exists(Path.Combine(x.FullName,"Play.cmd"))&&File.Exists(Path.Combine(x.FullName,"COMMIT.txt"))&&
                    File.Exists(Path.Combine(x.FullName,@"bin\appdata\native",Pc)))
                    .OrderByDescending(x=>File.GetLastWriteTimeUtc(Path.Combine(x.FullName,@"bin\appdata\native",Pc))).FirstOrDefault();
                if(old!=null)Migrate(old.FullName,false);
            }
        }
        Write(marker,new byte[]{1});
    }
    static string Pick(bool save,string file,string filter){
        using(FileDialog d=save?(FileDialog)new SaveFileDialog():new OpenFileDialog()){
            d.Filter=filter;d.FileName=save?file:"";d.RestoreDirectory=true;
            return d.ShowDialog()==DialogResult.OK?d.FileName:null;
        }
    }
    static void Transfer(bool export,bool saves){
        string path=Pick(export,saves?"B3-saves.zip":"B3-settings.zip","ZIP archive|*.zip");
        if(path==null)return;
        Idle();
        if(export)Export(path,saves);
        else {
            if(!Ask(saves?"Replace matching portable save cards? A backup will be kept.":"Import a trusted settings archive? This can change paths, bindings and enabled mods. A backup will be kept."))return;
            Restore(Unpack(path,saves),saves);
        }
        Note(export?"Export complete.":"Import complete.");
    }
    static void Share(bool export){
        string file=Pick(export,"WorldTour.ini","Gameplay preset|*.ini");
        if(file==null)return;
        Idle();
        if(export) Write(file,Utf.GetBytes(Preset("",false)));
        else {
            if(new FileInfo(file).Length>16384)throw new InvalidDataException("Preset is too large.");
            var bytes=Utf.GetBytes(Preset(Text(file),true));
            if(!Ask("Apply gameplay options to the current settings? Both saved slots will be kept."))return;
            Apply(Data,new Dictionary<string,byte[]>{{Pc,bytes}});
        }
        Note(export?"Gameplay preset saved.":"Gameplay preset applied.");
    }
    static Button Add(Form f,string label,int x,int y,Action action) {
        var b=new Button{Text=label,Left=x,Top=y,Width=221,Height=36};
        b.Click+=delegate{
            try{
                f.UseWaitCursor=true;status.Text="Working...";status.Refresh();
                action();status.Text="Ready";
                if(changed) f.Close();
            }catch(Exception ex){status.Text="No action pending";Note(ex.Message);}
            finally{f.UseWaitCursor=false;}
        };
        f.Controls.Add(b);return b;
    }
    static bool Manage(){
        bool play=false;
        using(var f=new Form{Text=Title,ClientSize=new Size(500,508),Font=new Font("Segoe UI",10),MaximizeBox=false,FormBorderStyle=FormBorderStyle.FixedDialog,StartPosition=FormStartPosition.CenterScreen,AutoScaleMode=AutoScaleMode.Dpi}){
            status=new Label{Text="Ready",Left=22,Top=456,Width=200,Height=25};
            f.Controls.Add(status);
            Action<string,int> heading=(text,y)=>f.Controls.Add(new Label{Text=text,Left=22,Top=y,Width=460,Height=25,Font=new Font(f.Font,FontStyle.Bold)});
            heading("GitHub updates   /   build "+Installed,16);
            var when=new ComboBox{Left=22,Top=46,Width=220,DropDownStyle=ComboBoxStyle.DropDownList};
            when.Items.AddRange(Periods);when.SelectedIndex=Period;f.Controls.Add(when);
            var auto=new CheckBox{Text="Auto-install on launch",Checked=Automatic,Left=255,Top=44,Width=220,Height=28};
            f.Controls.Add(auto);
            when.SelectedIndexChanged+=delegate{Period=when.SelectedIndex;Last=0;SaveOptions();};
            auto.CheckedChanged+=delegate{Automatic=auto.Checked;SaveOptions();};
            Add(f,"Check now",22,81,()=>Check(true,null));
            Add(f,"Install downloaded ZIP",256,81,()=>{string p=Pick(false,"","Build ZIP|*.zip");if(p!=null)Check(true,p);});
            heading("Transfer from another portable build",132);
            foreach(bool saves in new[]{false,true}){
                bool card=saves;
                Add(f,card?"Copy saves":"Copy settings",card?256:22,161,()=>{
                    using(var d=new FolderBrowserDialog{Description="Choose the old folder containing Play.cmd",ShowNewFolderButton=false})
                        if(d.ShowDialog()==DialogResult.OK)Migrate(d.SelectedPath,card);
                });
            }
            heading("Local backups and shareable gameplay presets",211);
            Add(f,"Export settings",22,240,()=>Transfer(true,false));
            Add(f,"Import settings",256,240,()=>Transfer(false,false));
            Add(f,"Export saves",22,283,()=>Transfer(true,true));
            Add(f,"Import saves",256,283,()=>Transfer(false,true));
            Add(f,"Export gameplay preset",22,326,()=>Share(true));
            Add(f,"Import gameplay preset",256,326,()=>Share(false));
            f.Controls.Add(new Label{Text="Checks run at startup. Only share gameplay presets. Full backups can contain local paths. Save tools cover portable profile cards.",Left=22,Top=378,Width=456,Height=58});
            Add(f,"Open B3N launcher",256,448,()=>{play=true;f.Close();});
            f.ShowDialog();
        }
        return play||changed;
    }
    [STAThread] static int Main(string[] args){
        if(args.Contains("--test"))return Test();
        try {
            Application.EnableVisualStyles();
            ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
            using(var mutex=new Mutex(false,@"Local\B3UpgradesManager")){
                if(!mutex.WaitOne(5000))throw new IOException("Another update is running.");
                try {
                    bool menu=args.Contains("--manage");
                    if(menu)for(int i=0;i<80&&Process.GetProcessesByName("Burnout3Launcher").Length>0;i++)Thread.Sleep(125);
                    Idle();
                    Directory.CreateDirectory(Data);LoadOptions();
                    if(!menu){
                        try{FirstRun();}catch(Exception e){Note("Migration skipped. "+e.Message);}
                        if(Due(DateTime.UtcNow.Ticks))try{Check(false,null);}catch(Exception e){
                            File.AppendAllText(Under(Data,"updates.log"),DateTime.UtcNow.ToString("s")+" "+e.Message+"\r\n");
                            if(e is IOException || e is InvalidDataException)Note("Update skipped. "+e.Message);
                        }
                    }
                    if(!menu||Manage())Game();
                } finally{mutex.ReleaseMutex();}
            }
            return 0;
        } catch(Exception e){Note(e.Message);return 1;}
    }
}
