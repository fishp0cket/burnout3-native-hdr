using System;
using System.IO;
using System.Linq;
using System.IO.Compression;
using System.Collections.Generic;
static partial class Manager {
    static void Assert(bool ok,string why) { if(!ok)throw new Exception(why); }
    static void Reject(Action a) {
        try{a();}catch(InvalidDataException){return;}
        throw new Exception("Unexpected acceptance");
    }
    static int Test(){
        string temp=Path.Combine(Path.GetTempPath(),"tour-"+Guid.NewGuid().ToString("N"));
        Root=temp;
        try{
            Directory.CreateDirectory(Data);
            var pc=Under(Data,Pc);
            Write(pc,Utf.GetBytes("version=5\nwtup_lift=7\na_stored=1\nb_stored=1\nextras_count=true\nmusic_folder=C:\\private\nwtup_import=1\nunknown=9"));
            Write(Under(Data,"mod-settings/b3wt-hud.ini"),Utf.GetBytes("bar=true"));
            Write(Under(Data,"launcher.ini"),Utf.GetBytes("game_dir=test\nsaves_dir=do-not-migrate\nupdate_check = 1\n"));
            Write(Under(Data,"saves/profile-1.sav"),new byte[]{9});
            string p=Preset("",false);
            Assert(p.Contains("wtup_lift")&&!p.Contains("private")&&!p.Contains("import")&&!p.Contains("extras_count")&&!p.Contains("stored"),"preset isolation");
            Reject(()=>Preset("b3_preset=1\nmusic_folder=private",true));
            Reject(()=>Preset("b3_preset=1\nwtup_lift=11",true));
            string settings=Under(temp,"settings.zip"),saves=Under(temp,"cards.zip");
            string pack=Path.Combine(Data,@"hd-pack\SLUS-21050");
            Directory.CreateDirectory(pack);
            File.AppendAllText(pc,"\nhd_pack_dir=<install>/appdata/native/hd-pack/SLUS-21050\nao_moving=4\nao_world=0\nambient_occlusion=1\n");
            Export(settings,false); Export(saves,true);
            var payload=Unpack(settings,false);
            Assert(!payload.Keys.Any(SaveName)&&payload.ContainsKey("mod-settings/b3wt-hud.ini"),"settings scope");
            Reject(()=>Unpack(settings,true));
            Write(pc,Utf.GetBytes("version=5\nwtup_pace=3\nwtup_lift=0"));
            File.Delete(Under(Data,"launcher.ini"));
            Write(Under(Data,"saves/profile-1.sav"),new byte[]{8});
            Restore(payload,false);
            var round=Ini(Text(pc));
            Assert(round["hd_pack_dir"]==pack && round["ao_moving"]=="4" && round["ao_world"]=="0" && round["ambient_occlusion"]=="1","HD and AO migration");
            Assert(round["wtup_pace"]=="3"&&round["wtup_lift"]=="7"&&round["b_stored"]=="1"&&!round.ContainsKey("unknown"),"merge");
            Assert(!Text(Under(Data,"launcher.ini")).Contains("do-not-migrate"),"save path");
            Assert(File.ReadAllBytes(Under(Data,"saves/profile-1.sav"))[0]==8,"save isolation");
            Restore(Unpack(saves,true),true);
            Assert(File.ReadAllBytes(Under(Data,"saves/profile-1.sav"))[0]==9,"card restore");
            Assert(Directory.GetDirectories(Path.Combine(temp,"Backups")).Length==2,"backup");
            Reject(()=>Under(temp,"../escaped"));
            Reject(()=>Under(temp,"bin/CON.txt"));
            foreach(int every in new[]{0,1,2,3,4}){
                Period=every;Last=DateTime.UtcNow.Ticks;
                SaveOptions();LoadOptions();
                Assert(Due(Last)==(every==1),"immediate check");
                Assert(Due(Last+TimeSpan.TicksPerDay*31)==(every!=0),"period");
            }
            var item=new Item{name=Asset,state="uploaded",digest="abc"};
            var release=new Release{tag_name="upgrades-dev-6",prerelease=true,assets=new[]{item}};
            Assert(Select(new[]{release},5).Number==6&&Select(new[]{release},6)==null,"feed");
            Write(Under(Root,"BUILD.txt"),Utf.GetBytes("5"));
            var zip=new MemoryStream();
            using(var archive=new ZipArchive(zip,ZipArchiveMode.Create,true)){
                foreach(string key in Required)using(var s=archive.CreateEntry(key).Open()){
                    var bytes=Utf.GetBytes(key=="BUILD.txt"?"6":key=="COMMIT.txt"?new string('a',40):"test");
                    s.Write(bytes,0,bytes.Length);
                }
            }
            var c=new Candidate{Number=6,Hash="bad"};
            Reject(()=>Verify(zip.ToArray(),c));
            c.Hash=Digest(zip.ToArray());
            var verified=Verify(zip.ToArray(),c);
            Install(verified);
            Assert(Installed==6&&Ini(Text(pc))["wtup_lift"]=="7","upgrade");
            Reject(()=>Verify(zip.ToArray(),c));
            var attempt=new Dictionary<string,byte[]>{{"README.txt",new byte[]{1}},{"blocked",new byte[]{2}}};
            Directory.CreateDirectory(Under(Root,"blocked"));
            try{Install(attempt);throw new Exception("Expected locked file error");}
            catch(IOException){}catch(UnauthorizedAccessException){}
            Assert(Text(Under(Root,"README.txt"))=="test","failed update rollback");
            Console.WriteLine("PASS transfer, save isolation, presets, timer, digest, replay refusal, install and rollback");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.ToString());return 1;}
        finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
    }
}
