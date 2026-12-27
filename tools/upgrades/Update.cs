using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Net;
using System.Web.Script.Serialization;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.RegularExpressions;
using System.Diagnostics;
using System.IO.Compression;
using System.Windows.Forms;

static partial class Manager {
    const string Repo="fishp0cket/burnout3-native-hdr";
    const string Api="https://api.github.com/repos/"+Repo;
    const string Asset="B3-Upgrades-Win64.zip";
    static readonly string[] Periods={"Off","Every launch","Daily","Weekly","Every 30 days"};
    static int Period=2;
    static bool Automatic=false;
    static long Last;
    static int Installed { get {return Int32.Parse(Text(Under(Root,"BUILD.txt")).Trim());} }
    static string Preferences {get{return Under(Data,"upgrades.cfg");}}
    static void LoadOptions() {
        var cfg=Ini(Text(Preferences));
        int value;
        if(cfg.ContainsKey("period")&&Int32.TryParse(cfg["period"],out value)&&value>=0&&value<Periods.Length) Period=value;
        Automatic=cfg.ContainsKey("auto")&&cfg["auto"]=="1";
        if(cfg.ContainsKey("last")) Int64.TryParse(cfg["last"],out Last);
    }
    static void SaveOptions() {
        Write(Preferences,Utf.GetBytes("period="+Period+"\nauto="+(Automatic?"1":"0")+"\nlast="+Last+"\n"));
    }
    static bool Due(long now){
        return Period!=0&&(Period==1||now<Last||now-Last>=new[]{0,0,1,7,30}[Period]*TimeSpan.TicksPerDay);
    }
    static byte[] Get(string url,int max){
        var req=(HttpWebRequest)WebRequest.Create(url);
        req.UserAgent="B3-Upgrades-Launcher";
        req.Timeout=15000;req.ReadWriteTimeout=30000;
        using(var response=req.GetResponse())
        using(var stream=response.GetResponseStream())
        using(var buffer=new MemoryStream()){
            if(response.ResponseUri.Scheme!="https")throw new InvalidDataException("Expected HTTPS");
            byte[] data=new byte[65536];
            int n;
            while((n=stream.Read(data,0,data.Length))>0){
                if(buffer.Length+n>max)throw new InvalidDataException("Download too large");
                buffer.Write(data,0,n);
            }
            return buffer.ToArray();
        }
    }
    static T Json<T>(string path) {
        var js=new JavaScriptSerializer{MaxJsonLength=4194304};
        return js.Deserialize<T>(Utf.GetString(Get(Api+path,4194304)));
    }
    public class Release {public string tag_name{get;set;} public bool draft{get;set;} public bool prerelease{get;set;} public Item[] assets{get;set;}}
    public class Item {public long id{get;set;} public string name{get;set;} public string digest{get;set;} public bool expired{get;set;} public long size{get;set;} public string state{get;set;}}
    public class Runs {public Run[] workflow_runs{get;set;}}
    public class Run {public long id{get;set;} public long run_number{get;set;} public string head_sha{get;set;} public string head_branch{get;set;} public string conclusion{get;set;}}
    public class Artifacts {public Item[] artifacts{get;set;}}
    class Candidate {public int Number;public string Hash,Url,Commit;public long Id;}
    static Candidate Select(Release[] releases,int current){
        Candidate best=null;
        foreach(var r in releases){
            if(r.draft||!r.prerelease||r.assets==null)continue;
            var match=Regex.Match(r.tag_name??"",@"\Aupgrades-dev-([1-9][0-9]{0,7})\z");
            if(!match.Success)continue;
            int n=Int32.Parse(match.Groups[1].Value);
            if(n<=current || (best!=null&&best.Number>=n))continue;
            var a=r.assets.SingleOrDefault(x=>x.name==Asset&&x.state=="uploaded");
            if(a==null)continue;
            best=new Candidate{Number=n, Hash=a.digest,Url="https://github.com/"+Repo+"/releases/download/"+r.tag_name+"/"+Asset};
        }
        return best;
    }
    static Candidate Latest(){
        if(Schema.PublicFeed) return Select(Json<Release[]>("/releases?per_page=50"),Installed);
        var runs=Json<Runs>("/actions/workflows/upgrades-dev.yml/runs?branch=upgrades-dev&event=push&status=success&per_page=10");
        foreach(var run in runs.workflow_runs.OrderByDescending(x=>x.run_number)){
            if(run.run_number<=Installed||run.conclusion!="success"||run.head_branch!="upgrades-dev")continue;
            var a=Json<Artifacts>("/actions/runs/"+run.id+"/artifacts").artifacts.SingleOrDefault(x=>!x.expired&&x.name=="B3-Upgrades-Win64-"+run.run_number);
            if(a!=null)return new Candidate{Number=checked((int)run.run_number),Id=a.id,Hash=a.digest,Commit=run.head_sha};
        }
        return null;
    }
    static byte[] Download(Candidate c) {
        if(c.Url!=null)return Get(c.Url,160*1048576);
        var gh=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),@"GitHub CLI\gh.exe");
        if(!File.Exists(gh))throw new IOException("For automatic Actions downloads, install GitHub CLI and sign in with gh auth login. You can also download the ZIP from GitHub and use Install ZIP.");
        var start=new ProcessStartInfo(gh,"api --hostname github.com repos/"+Repo+"/actions/artifacts/"+c.Id+"/zip"){
            UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true};
        start.EnvironmentVariables["GH_PROMPT_DISABLED"]="1";
        using(var p=Process.Start(start))
        using(var ms=new MemoryStream()){
            var copy=p.StandardOutput.BaseStream.CopyToAsync(ms);
            if(!p.WaitForExit(120000)){p.Kill();throw new IOException("Download timed out");}
            copy.Wait();
            if(p.ExitCode!=0)throw new IOException("GitHub download failed. Check gh auth status.");
            return ms.ToArray();
        }
    }
    static string Digest(byte[] b){
        using(var sha=SHA256.Create())return "sha256:"+BitConverter.ToString(sha.ComputeHash(b)).Replace("-","").ToLowerInvariant();
    }
    static readonly string[] Required={"Play.cmd","Manage.cmd","Upgrades.exe","BUILD.txt","COMMIT.txt","README.txt","SHA256SUMS.txt",
        "bin/Burnout3Launcher.exe","bin/native_play.exe","bin/b3render.dll","bin/SDL3.dll","bin/b3-icon.png","bin/b3modtool.exe",
        "bin/appdata/native/mods/b3wt-hud/mod.ini","bin/appdata/native/mods/b3wt-hud/scripts/main.lua"};
    static Dictionary<string,byte[]> Verify(byte[] zip,Candidate c) {
        if(c.Number<=Installed || !String.Equals(Digest(zip),c.Hash,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Build number or GitHub SHA-256 mismatch. No changes made.");
        var files=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
        using(var z=new ZipArchive(new MemoryStream(zip),ZipArchiveMode.Read)){
            if(z.Entries.Count>256||z.Entries.Sum(x=>x.Length)>512L*1048576)throw new InvalidDataException("Package too large");
            foreach(var e in z.Entries){
                string k=e.FullName.Replace('\\','/');
                if(k.EndsWith("/")||k=="bin/appdata/native/mods.ini") continue;
                if(!Required.Contains(k)&&k!="bin/WorldTour.pnach.example"&&!Regex.IsMatch(k,@"\ALICENSES/[\w.-]+\.txt\z"))throw new InvalidDataException("Unexpected update file "+k);
                Under(Root,k);
                files.Add(k,ReadEntry(e,400*1048576));
            }
        }
        if(Required.Any(k=>!files.ContainsKey(k)||files[k].Length==0))throw new InvalidDataException("Incomplete game package");
        var commit=Utf.GetString(files["COMMIT.txt"]).Trim();
        if(Utf.GetString(files["BUILD.txt"]).Trim()!=c.Number.ToString()||!Regex.IsMatch(commit,"^[a-f0-9]{40}$")||
           (c.Commit!=null&&c.Commit!=commit))throw new InvalidDataException("Wrong build metadata");
        return files;
    }
    static void Install(Dictionary<string,byte[]> files){
        Idle();
        string undo=Backup;
        Directory.CreateDirectory(undo);
        Export(Path.Combine(undo,"settings.zip"),false);
        var moved=new List<string>();var added=new List<string>();
        try {
            foreach(var x in files.OrderBy(x=>x.Key=="BUILD.txt"?2:x.Key=="Upgrades.exe"?1:0)){
                string dst=Under(Root,x.Key),old=Under(undo,x.Key);
                Directory.CreateDirectory(Path.GetDirectoryName(old));
                if(File.Exists(dst)){File.Move(dst,old);moved.Add(x.Key);}
                Write(dst,x.Value);added.Add(x.Key);
            }
        } catch {
            added.Reverse();moved.Reverse();
            foreach(string k in added)File.Delete(Under(Root,k));
            foreach(string k in moved)File.Move(Under(undo,k),Under(Root,k));
            throw;
        }
    }
}
