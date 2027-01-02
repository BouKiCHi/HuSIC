local frame=0;local button=0;local sel=0;local bad=false
local vram=emu.memType.pceVideoRam;local width=32;local base=0
local function tile(x,y)return emu.read16(2*(width*y+x),vram)end
local function text(x,y,s)for i=1,#s do if tile(x+i-1,y)~=base+s:byte(i)-32 then return false end end return true end
local function check(c,m) if not c then bad=true;emu.log('FAIL '..m) else emu.log('OK '..m) end end
emu.addMemoryCallback(function(a,v) sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) if sel==0 then return(v&0xf0)|((~button)&0xf) elseif sel==1 then return(v&0xf0)|((~(button>>4))&0xf)end return(v&0xf0)|0xf end,emu.callbackType.read,0x1000,0x1000)
emu.addEventCallback(function()
 frame=frame+1
 if frame==60 then
  for _,w in ipairs({32,64,128}) do width=w;base=tile(5,3)-string.byte('S')+32;if text(5,3,'SELECT SONG')then break end end
  check(text(7,6,'Song 001 ABCDEFGHIJKLMNO'),'first title truncated to 24');check(text(7,20,'Song 008'),'eighth row');button=0x80
 elseif frame==70 then button=0
 elseif frame==100 then
  check(text(7,6,'Song 009'),'ninth page');check(text(1,6,'>'),'selected ninth');check(text(1,8,'                               '),'blank second row');button=0x20
 elseif frame==110 then button=0
 elseif frame==140 then
  check(text(7,6,'Song 001'),'wrap first page');check(text(1,6,'>'),'selected first');emu.log(bad and 'ROM_FAIL' or 'ROM_PASS')
 end
end,emu.eventType.endFrame)