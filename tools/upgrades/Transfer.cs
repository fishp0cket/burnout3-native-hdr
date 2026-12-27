using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Linq;
using System.Collections.Generic;
using System.IO.Compression;
using System.Security.Cryptography;

static partial class Manager {
    static string Root = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    static string Data { get { return Path.Combine(Root, @"bin\appdata\native"); } }
    static string Backup { get { return Path.Combine(Root,"Backups", DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+"-"+Guid.NewGuid().ToString("N").Substring(0,6)); } }
    static readonly UTF8Encoding Utf = new UTF8Encoding(false,true);
    const string Pc="pc_settings.ini";
    static readonly string[] Names={Pc,"launcher.ini","controls.ini","mods.ini","music_modes.ini","mod-settings/b3wt-hud.ini"};
    static string Under(string dir,string rel) {
        if(String.IsNullOrEmpty(rel)||rel.Contains("\\")||rel.Contains(":")||Path.IsPathRooted(rel)) throw new InvalidDataException("Invalid relative path");
        foreach(string part in rel.Split('/')){
            if(!Regex.IsMatch(part,@"\A[a-zA-Z0-9_.-]+\z")||part.EndsWith(".")||
               Regex.IsMatch(part,@"^(con|prn|aux|nul|com\d|lpt\d)(\.|$)",RegexOptions.IgnoreCase)) throw new InvalidDataException(rel);
            dir=Path.Combine(dir,part);
            if((File.Exists(dir)||Directory.Exists(dir)) && (File.GetAttributes(dir)&FileAttributes.ReparsePoint)!=0) throw new InvalidDataException("Linked path "+dir);
        }
        return dir;
    }
    static void Write(string path,byte[] value) {
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string tmp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try {
            File.WriteAllBytes(tmp,value);
            if(File.Exists(path)) File.Replace(tmp,path,null); else File.Move(tmp,path);
        } finally { if(File.Exists(tmp)) File.Delete(tmp); }
    }
    static void Apply(string root, Dictionary<string,byte[]> files) {
        string undo=Backup;
        var done=new List<string>();
        Directory.CreateDirectory(undo);
        foreach(string key in files.Keys) {
            string path=Under(root,key);
            if(File.Exists(path)) Write(Under(undo,key),File.ReadAllBytes(path));
        }
        File.WriteAllLines(Path.Combine(undo,"changed.txt"),files.Keys);
        try {
            foreach(var row in files) {
                Write(Under(root,row.Key),row.Value);
                done.Add(row.Key);
            }
        } catch {
            done.Reverse();
            foreach(string key in done) {
                string old=Under(undo,key), path=Under(root,key);
                if(File.Exists(old)) Write(path,File.ReadAllBytes(old)); else File.Delete(path);
            }
            throw;
        }
    }
    static Dictionary<string,string> Ini(string input) {
        var rows=new Dictionary<string,string>();
        foreach(string line in input.TrimStart('\uFEFF').Split('\n')){
            int i=line.IndexOf('=');
            if(i<1) continue;
            string key=line.Substring(0,i).Trim();
            if(Regex.IsMatch(key,@"\A[a-zA-Z0-9_]+\z")) rows[key]=line.Substring(i+1).Trim();
        }
        return rows;
    }
    static string Lines(Dictionary<string,string> d) {
        return String.Join("\r\n",d.Select(k=>k.Key+" = "+k.Value))+"\r\n";
    }
    static string Text(string path) {return File.Exists(path)?File.ReadAllText(path,Utf):"";}
    static bool SaveName(string k) {return Regex.IsMatch(k,@"\Asaves/(active-slot\.txt|profile-[1-5]\.sav)\z");}
    static bool ConfigName(string k) {return Names.Contains(k)||Regex.IsMatch(k,@"\Amod-settings/[a-zA-Z0-9_-][a-zA-Z0-9_.-]{0,95}\.ini\z");}
    static byte[] ReadEntry(ZipArchiveEntry e,int max){
        if(e.Length>max) throw new InvalidDataException("File too large");
        using(var s=e.Open()){
            byte[] b=new byte[(int)e.Length];
            for(int i=0;i<b.Length;){
                int n=s.Read(b,i,b.Length-i);
                if(n==0)throw new EndOfStreamException();
                i+=n;
            }
            if(s.ReadByte()!=-1)throw new InvalidDataException();
            return b;
        }
    }
    // Resolve portable HD paths while the previous program folder is known.
    // Keep the files in place. A settings archive never includes texture data.
    static void PreserveHD(Dictionary<string,byte[]> map,string data) {
        string bin=Path.GetFullPath(Path.Combine(data,@"..\.."));
        string fallback=Path.Combine(data,@"hd-pack\SLUS-21050");
        foreach(string name in new[]{Pc,"launcher.ini"}) {
            if(!map.ContainsKey(name))continue;
            string key=name==Pc?"hd_pack_dir":"hd_pack_install";
            string original=Utf.GetString(map[name]);
            var ini=Ini(original);
            string path;
            ini.TryGetValue(key,out path);
            if(String.IsNullOrEmpty(path)){
                if(name!=Pc || !Directory.Exists(fallback))continue;
                path=fallback;
            }else if(path.StartsWith("<install>/")||path.StartsWith(@"<install>\")){
                string tail=path.Substring(10).Replace('/','\\');
                if(Path.IsPathRooted(tail)||tail.Split('\\').Contains(".."))continue;
                path=Path.Combine(bin,tail);
            }else continue;
            if(!Directory.Exists(path))continue;
            string line=key+" = "+path;
            var match=new Regex(@"(?m)^[ \t]*"+key+@"[ \t]*=[^\r\n]*");
            map[name]=Utf.GetBytes(match.IsMatch(original)?match.Replace(original,m=>line):original+"\n"+line+"\n");
        }
    }
    static Dictionary<string,byte[]> Capture(string data,bool saves) {
        var map=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
        var names=new List<string>();
        if(saves) {
            names.Add("saves/active-slot.txt");
            for(int i=1;i<=5;i++) names.Add("saves/profile-"+i+".sav");
        } else {
            names.AddRange(Names);
            string dir=Under(data,"mod-settings");
            if(Directory.Exists(dir)) foreach(string file in Directory.GetFiles(dir,"*.ini")){
                string k="mod-settings/"+Path.GetFileName(file);
                if(ConfigName(k))names.Add(k);
            }
        }
        foreach(string k in names) {
            string p=Under(data,k);
            if(!File.Exists(p))continue;
            if(new FileInfo(p).Length>(saves?33554432:1048576))throw new InvalidDataException(k);
            map[k]=File.ReadAllBytes(p);
        }
        if(!saves)PreserveHD(map,data);
        if(map.Count==0 || (saves&&!map.Keys.Any(k=>k.EndsWith(".sav"))))throw new InvalidDataException(saves?"No portable profile cards found. Select a build with saves in bin/appdata/native/saves.":"No settings found.");
        return map;
    }
    static void Export(string path,bool saves) {
        var map=Capture(Data,saves);
        map["format.txt"]=Utf.GetBytes(saves?"B3-SAVES-1":"B3-SETTINGS-1");
        using(var ms=new MemoryStream()){
            using(var z=new ZipArchive(ms,ZipArchiveMode.Create,true))
                foreach(var x in map) using(var s=z.CreateEntry(x.Key).Open()) s.Write(x.Value,0,x.Value.Length);
            Write(path,ms.ToArray());
        }
    }
    static Dictionary<string,byte[]> Unpack(string path,bool saves) {
        var map=new Dictionary<string,byte[]>(StringComparer.OrdinalIgnoreCase);
        using(var z=ZipFile.OpenRead(path)){
            if(z.Entries.Count>256 || z.Entries.Sum(e=>e.Length)>(saves?180:16)*1048576L) throw new InvalidDataException("Archive too large");
            foreach(var e in z.Entries) {
                string k=e.FullName;
                if(k!="format.txt" && !(saves?SaveName(k):ConfigName(k))) throw new InvalidDataException("Unexpected file "+k);
                map.Add(k,ReadEntry(e,saves?33554432:1048576));
            }
        }
        if(!map.ContainsKey("format.txt")||Utf.GetString(map["format.txt"])!=(saves?"B3-SAVES-1":"B3-SETTINGS-1"))throw new InvalidDataException("Wrong backup type or version");
        map.Remove("format.txt");
        return map;
    }
    static void Restore(Dictionary<string,byte[]> map,bool saves) {
        if(map.Count==0)throw new InvalidDataException("Empty backup");
        if(saves && !map.Keys.Any(k=>k.EndsWith(".sav")))throw new InvalidDataException("No profiles");
        foreach(string k in map.Keys.ToList()) {
            if(saves) {
                if(!SaveName(k)||map[k].Length==0) throw new InvalidDataException(k);
                continue;
            }
            if(!ConfigName(k)) throw new InvalidDataException(k);
            string incoming=Utf.GetString(map[k]);
            if(incoming.IndexOf('\0')>=0) throw new InvalidDataException(k);
            if(k==Pc) {
                var old=Ini(incoming);
                int version;
                if(!old.ContainsKey("version") || !Int32.TryParse(old["version"],out version)||version!=Schema.Version)
                    throw new InvalidDataException("Unsupported PC settings version. This build reads version "+Schema.Version+".");
                var target=Ini(Text(Under(Data,k)));
                foreach(var x in old) if(Schema.Keys.Contains(x.Key))target[x.Key]=x.Value;
                target["version"]=Schema.Version.ToString();
                map[k]=Utf.GetBytes(Lines(target));
            } else if(k=="launcher.ini") {
                // Never redirect saves or import the upstream update cache.
                var safe=incoming.Split('\n').Where(x=>!Regex.IsMatch(x,@"^\s*(saves_dir\s*=|update_)",RegexOptions.IgnoreCase)).ToList();
                safe.AddRange(Text(Under(Data,k)).Split('\n').Where(x=>Regex.IsMatch(x,@"^\s*saves_dir\s*=")));
                safe.Add("update_check = 0");
                map[k]=Utf.GetBytes(String.Join("\n",safe)+"\n");
            }
        }
        Apply(Data,map);
    }
    static string Preset(string input,bool importing) {
        var settings=Ini(Text(Under(Data,Pc)));
        var source=importing ? Ini(input) : settings;
        var dest=importing ? settings : new Dictionary<string,string>();
        if(importing && (!source.ContainsKey("b3_preset")||source["b3_preset"]!="1"))throw new InvalidDataException("Unknown preset format");
        int count=0;
        foreach(var row in source) {
            if(!Schema.Limits.ContainsKey(row.Key)) {
                if(importing && row.Key!="b3_preset")throw new InvalidDataException("Unsupported preset key "+row.Key);
                continue;
            }
            int value;
            string v=row.Value;
            if(row.Key=="crash_camera") v=v=="true"?"1":v=="false"?"0":v;
            if(!Int32.TryParse(v,out value)||value<0||value>Schema.Limits[row.Key]) throw new InvalidDataException(row.Key);
            dest[row.Key]=value.ToString();count++;
        }
        if(count==0)throw new InvalidDataException("Save gameplay settings in the game first.");
        if(importing)dest["version"]=Schema.Version.ToString(); else dest["b3_preset"]="1";
        return Lines(dest);
    }
}
