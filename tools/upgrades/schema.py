"""Generate the allowlist directly from the game's INI registry."""
from pathlib import Path
import json, re
source = Path("src/b3settings/settings.cpp").read_text(encoding="utf-8")
version = re.search(r'kIniVersion\s*=\s*(\d+)',Path("include/b3settings/settings.h").read_text(encoding="utf-8"))[1]
rows = re.findall(r'\{"(\w+)",\s*[^,]+,\s*[^,]+,\s*-?\d+,\s*(-?\d+)\}',source)
keys = sorted({k for k,n in rows}|{"hd_pack_dir","music_folder","language","filter"})
limits = {k:int(n) for k,n in rows if (k.startswith("wtup_") and k not in ("wtup_import","wtup_slot","wtup_category")) or k in ("world_tour_traffic","world_tour_traffic_check")}
limits["crash_camera"]=1
assert len(keys)>150 and "a_stored" in keys and limits["wtup_lift"]==10
out = """using System.Collections.Generic;
static class Schema {
    public const int Version = %s;
    public static readonly bool PublicFeed = false;
    public static readonly HashSet<string> Keys=new HashSet<string>{%s};
    public static readonly Dictionary<string,int> Limits=new Dictionary<string,int>{%s};
}
""" % (version,','.join(map(json.dumps,keys)),','.join('{"%s",%d}'%(k,v) for k,v in limits.items()))
Path("Schema.cs").write_text(out,encoding='utf-8')
