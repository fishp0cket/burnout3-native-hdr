-- HUD 01. Offline view 0, API 3. No writes or calls into the game.
local options={
 {"progress","Race percentage"}, {"bar","Progress bar"}, {"remaining","Distance remaining"},
 {"lap","Current / total laps"}, {"leader","Gap to leader",false},{"behind","Gap to car behind",false},
 {"boost","Boost percentage",false},{"health","Road Rage health"},{"clock","Road Rage time left"},
 {"takes","Takedowns"},{"speed","Digital speed",false},{"accel","Estimated G",false}}
for _,v in ipairs(options) do
 b3.settings.add{key=v[1],label=v[2],kind="toggle",default=v[3]~=false}
end
local on,read=b3.settings.get,b3.mem.read
local function valid(x) return x and x>-1e8 and x<1e8 end
local function unit(x) return math.min(1,math.max(0,x)) end
local function f(a) return read("f32",a) end
local function i(a) return read("s32",a) end
local function ptr(a)
 local p=read("u32",a)
 if p and p>=0x100000 and p<0x1ff0000 and p%4==0 then return p end
end
-- CB3Score GetTotalRaceAmount and GetTotalRaceDistFromStartPos.
local function route(laps)
 local base,n=ptr(0x64d364),i(0x64d368)
 if not base or not n or n<1 or n>65536 or base+8*n>0x2000000 or laps<1 or laps>64 then return end
 local length=f(base+8*(n-1))
 if not valid(length) or length<=0 then return end
 local circuit=read("u8",0x64d378)==0
 return length*laps,function(sc)
  local start,j,t,k=f(sc+0x28c),i(sc+0x34c),f(sc+0x348),i(sc+0x350)
  if not valid(start) or start==-1 or not j or j<0 or j>=n or not valid(t) or not k then return end
  local a=j==0 and 0 or f(base+8*(j-1))
  local b=f(base+8*j)
  if not valid(a) or not valid(b) or b<a then return end
  local d=a+t*(b-a)+(circuit and (k+1)*length or 0)
  if valid(d) then return d-start,d end
 end
end
-- Approximate world acceleration from consecutive velocity estimates. Reset on discontinuity.
local prev
local function accel(p,t)
 local old=prev
 if old and t==old.t then return old.g end
 prev={t=t,x=p.x,y=p.y,z=p.z}
 if not old then return end
 local dt=t-old.t
 if dt<=0 or dt>0.2 then return end
 local x,y,z=(p.x-old.x)/dt,(p.y-old.y)/dt,(p.z-old.z)/dt
 if x*x+y*y+z*z>22500 then return end
 prev.v={x,y,z,dt}
 if old.v then
  local g=math.sqrt((x-old.v[1])^2+(y-old.v[2])^2+(z-old.v[3])^2)*2/(dt+old.v[4])/9.80665
  if g<30 then prev.g=old.g and old.g+(g-old.g)*math.min(1,dt*8) or g end
 end
 return prev.g
end
local white,amber,bg=b3.rgba(255,255,255),b3.rgba(255,187,49),b3.rgba(10,15,25,194)
local quad,txt=b3.draw.quad,b3.draw.text
local function panel(y,items)
 if #items==0 then return end
 local w=0
 for _,it in ipairs(items) do w=w+it[2] end
 local x=320-w/2
 quad(x,y,w,17,bg)
 for _,it in ipairs(items) do
  txt(x+5,y+4,9,white,it[1])
  if it[3] then
   -- The stroke font lacks %. Draw its slash and dots.
   local u=x+it[2]-16
   txt(u,y+4,9,amber,"/")
   quad(u,y+4,2,2,amber)
   quad(u+6,y+11,2,2,amber)
  end
  x=x+it[2]
 end
end
local function pct(x) return math.floor(unit(x)*100+0.5) end
b3.on_frame(function()
 local r=b3.view.race()
 local rr=r.logic==0x4dee00
 if not r.active or r.split_screen or not (rr or r.logic==0x4de980 or r.logic==0x4debc0 or r.logic==0x4dece0) then prev=nil return end
 local s,p=b3.view.score(),b3.view.player()
 if not s or not p or s.state<1 or s.state>3 or (s.finish~=0 and s.finish~=1 and s.finish~=4) then prev=nil return end
 local sc=p.car+0x10c0
 local top,mid,low={},{},{}
 if not rr and s.laps>0 then
  local total,dist=route(s.laps)
  if dist then
   local d,abs=dist(sc)
   if d then
    local done=s.finish==1 or s.finish==4
    local frac=done and 1 or unit(d/total)
    if on("bar") then
     quad(203,19,234,6,bg)
     if frac>0 then quad(205,21,230*frac,2,amber) end
    end
    if on("progress") then top[#top+1]={tostring(done and 100 or math.min(99,math.floor(frac*100))),50,true} end
    if on("remaining") then top[#top+1]={math.ceil(math.max(0,(1-frac)*total-0.000001)).." M LEFT",122} end
    if not done and (on("leader") or on("behind")) then
     local ahead,back=0,nil
     for j=1,r.cars-1 do
      local car=ptr(0x64d388+4*j)
      if car then
       local other=car+0x10c0
       local finish=i(other+8)
       if finish==0 or finish==1 then
        local _,v=dist(other)
        if v then
         local diff=v-abs
         if diff>ahead then ahead=diff elseif diff<0 and (not back or -diff<back) then back=-diff end
        end
       end
      end
     end
     if on("leader") and ahead>0 then mid[#mid+1]={"LEADER +"..math.floor(ahead+0.5).." M",148} end
     if on("behind") and back then mid[#mid+1]={"BEHIND -"..math.floor(back+0.5).." M",148} end
    end
   end
  end
  if on("lap") and s.lap>=0 and s.laps<=8 then top[#top+1]={"LAP "..math.min(s.laps,s.laps_done+1).."/"..s.laps,92} end
 end
 if rr then
  local h,limit=f(sc+0x5f4),f(sc+0x2d0)
  if on("health") and valid(h) then top[#top+1]={"HP "..pct(h),74,true} end
  if on("clock") and valid(limit) and limit>0 and limit<86400 and valid(s.time) then
   local secs=math.max(0,math.ceil(limit-s.time))
   top[#top+1]={string.format("TIME %d:%02d",secs//60,secs%60),115}
  end
 end
 if on("takes") and not r.time_attack then low[#low+1]={"TD "..s.takedowns,72} end
 if on("boost") then
  local cap,amt=f(sc+0x100),f(sc+0x104)
  if valid(cap) and cap>0 and valid(amt) then low[#low+1]={"BOOST "..pct(amt/cap),101,true} end
 end
 if on("speed") then low[#low+1]={p.speed_shown..(p.speed_factor>3 and " KM/H" or " MPH"),88} end
 if on("accel") then
  local g=accel(p,r.timer)
  if g then low[#low+1]={string.format("%.1f G",g),62} end
 else prev=nil end
 panel(27,top)
 panel(46,mid)
 panel(394,low)
end)
