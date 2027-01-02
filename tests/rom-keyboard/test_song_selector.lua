local frame=0
local button=0
local sel=0
local bad=false
local vram=emu.memType.pceVideoRam
local width=32
local base=0
local master=-1
local waitBefore=''
local function tile(x,y) return emu.read16(2*(width*y+x),vram) end
local function check(c,m) if not c then bad=true; emu.log("FAIL "..m) else emu.log("OK "..m) end end
local function text(x,y,s)
 for i=1,#s do if tile(x+i-1,y)~=base+s:byte(i)-32 then return false end end
 return true
end
local function row(x,y,n)
 local s=''
 for i=0,n-1 do local c=tile(x+i,y)-base+32; s=s..((c>=32 and c<=126) and string.char(c) or '?') end
 return s
end
emu.addMemoryCallback(function(a,v) sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v)
 if sel==0 then return (v&0xf0)|((~button)&0xf) end
 if sel==1 then return (v&0xf0)|((~(button>>4))&0xf) end
 return (v&0xf0)|0xf
end,emu.callbackType.read,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) master=v end,emu.callbackType.write,0x0801,0x0801)
emu.addEventCallback(function()
 frame=frame+1
 if frame==40 then
  local found=false
  for _,w in ipairs({32,64,128}) do
   width=w;base=tile(5,3)-string.byte('S')+32
   if text(5,3,'SELECT SONG') then found=true;break end
  end
  check(found,'menu')
  check(text(5,2,'HuSIC 0.53'),'version title')
  emu.log(row(0,6,32)..' | '..row(0,8,32)..' | '..row(0,10,32))
  check(text(7,6,'First Song'),'first title')
  check(text(7,8,'Second Song'),'second title')
  check(text(7,10,'three'),'filename fallback')
  check(text(2,23,'D-PAD: SELECT  I/RUN: PLAY'),'confirm help')
  button=0x80
 elseif frame==50 then button=0
 elseif frame==70 then
  check(text(1,10,'>'),'left wraps to third');button=8
 elseif frame==80 then button=0
 elseif frame==110 then
  check(text(2,2,'three'),'third now playing')
  check(text(26,8,'E  o1'),'third note')
  button=4
 elseif frame==120 then button=0
 elseif frame==140 then
  check(text(2,8,'TRACK A  /  PARAMETERS'),'detail');button=8
 elseif frame==150 then button=0
 elseif frame==170 then
  check(text(2,3,'PAUSED'),'paused')
  check(master==0,'master mute')
  waitBefore=row(15,18,2)
 elseif frame==215 then
  check(row(15,18,2)==waitBefore,'wait frozen');button=8
 elseif frame==225 then button=0
 elseif frame==245 then
  check(text(2,3,'PLAYING'),'resumed')
  check(master==255,'master restored')
  check(row(15,18,2)~=waitBefore,'wait advances')
  button=1
 elseif frame==255 then button=0
 elseif frame==285 then
  check(text(26,8,'E  o1'),'restart first note')
  button=2
 elseif frame==295 then button=0
 elseif frame==325 then
  check(text(5,3,'SELECT SONG'),'menu returned')
  check(text(1,10,'>'),'retained selection');button=0x80
 elseif frame==335 then button=0
 elseif frame==355 then
  check(text(1,8,'>'),'second selected');button=1
 elseif frame==365 then button=0
 elseif frame==395 then
  check(text(2,2,'Second Song'),'second playing (I button)')
  check(text(26,8,'G  o5'),'second note')
  emu.log(bad and 'ROM_FAIL' or 'ROM_PASS')
 end
end,emu.eventType.endFrame)