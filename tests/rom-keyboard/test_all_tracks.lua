-- Mesen headless regression for all-tracks.pce; injects RUN and SELECT.
local frame=0
local buttons=0
local sel=0
local bad=false
local vram=emu.memType.pceVideoRam
local width=32
local base=0
local function tile(x,y) return emu.read16(2*(width*y+x),vram) end
local function check(c,m) if not c then bad=true; emu.log("FAIL "..m) end end
local function text(x,y,s)
 for i=1,#s do if tile(x+i-1,y)~=base+s:byte(i)-32 then return false end end
 return true
end
emu.addMemoryCallback(function(a,v) sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v)
 if sel==0 then return (v&0xf0)|((~buttons)&0xf) end
 return (v&0xf0)|0xf
end,emu.callbackType.read,0x1000,0x1000)
emu.addEventCallback(function()
 frame=frame+1
 if frame==20 then
  local found=false
  for _,w in ipairs({32,64,128}) do
   width=w
   base=tile(5,3)-string.byte('S')+32
   if text(5,3,'SELECT SONG') then found=true;break end
  end
  check(found,"song selection")
  emu.log("BAT width "..width.." font "..base)
  buttons=8
 elseif frame==30 then buttons=0
 elseif frame==60 then
  check(text(2,7,"ALL TRACKS / NOTE MONITOR"),"all-track header")
  local rows={8,10,13,15,18,20}
  local notes={"C  o2","C# o2","G  o3","E  o4","D  o2","B  o5"}
  for i=1,6 do
   check(text(23,rows[i],string.char(64+i)..":"),"channel label "..i)
   check(text(26,rows[i],notes[i]),"note "..i.." "..notes[i])
   check(text(23,rows[i]+1,"VOL"),"volume label "..i)
  end
  for i=0,8 do
   local x=2+(i%3)*7;local y=8+math.floor(i/3)*5
   check(text(x,y+4,"o"..i),"octave "..i)
   local t=tile(x,y)
   check(t>=0x300 and t<=0x333,"key tile "..i)
  end
  emu.log("all tracks and nine keyboard octaves visible")
  buttons=4
 elseif frame==72 then buttons=0
 elseif frame==84 then
  check(text(2,8,"TRACK A  /  PARAMETERS"),"detail header")
  check(text(8,11,"WAVE"),"wave mode")
  buttons=4
 elseif frame==96 then buttons=0
 elseif frame==112 then
  check(text(2,7,"ALL TRACKS / NOTE MONITOR"),"returned all tracks")
  emu.log(bad and "ROM_FAIL" or "ROM_PASS")
 end
end,emu.eventType.endFrame)
