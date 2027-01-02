local frame,button,sel,ch=0,0,0,0
local w,a,no,lo,hi={},0,0,0,0
local bad=false
local vram=emu.memType.pceVideoRam
local width,base=64,128
local function text(x,y,s) for i=1,#s do if emu.read16(2*(width*y+x+i-1),vram)~=base+s:byte(i)-32 then return false end end return true end
local function check(c,m) if not c then bad=true;emu.log('FAIL '..m) else emu.log('OK '..m) end end
emu.addMemoryCallback(function(a,v) sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) if sel==0 then return (v&0xf0)|((~button)&0xf) elseif sel==1 then return(v&0xf0)|((~(button>>4))&0xf) end return(v&0xf0)|0xf end,emu.callbackType.read,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) ch=v&7 end,emu.callbackType.write,0x0800,0x0800)
emu.addMemoryCallback(function(a,v) if ch==0 then w[#w+1]=v end end,emu.callbackType.write,0x0806,0x0806)
emu.addMemoryCallback(function(addr,v) if ch==0 then a=v end end,emu.callbackType.write,0x0804,0x0804)
emu.addMemoryCallback(function(addr,v) if ch==4 then no=v end end,emu.callbackType.write,0x0807,0x0807)
emu.addMemoryCallback(function(addr,v) if ch==0 then lo=v end end,emu.callbackType.write,0x0802,0x0802)
emu.addMemoryCallback(function(addr,v) if ch==0 then hi=v&15 end end,emu.callbackType.write,0x0803,0x0803)
local function wave(saw) for i=0,31 do local expect=saw and i or (i<16 and 0 or 31); if w[#w-31+i]~=expect then return false end end return true end
emu.addEventCallback(function()
 frame=frame+1
 if frame==40 then check(text(7,6,'Square Local'),'menu title 1');check(text(7,8,'Saw Local'),'menu title 2');button=1
 elseif frame==50 then button=0
 elseif frame==120 then check(text(2,2,'Square Local'),'first title');check(wave(false),'first square waveform');check((a&31)==12,'first volume 12');check(no==0x81,'first noise envelope 2');check(hi*256+lo==427,'first pitch '..(hi*256+lo));button=2
 elseif frame==130 then button=0
 elseif frame==165 then check(text(5,3,'SELECT SONG'),'menu restored');button=0x20
 elseif frame==175 then button=0
 elseif frame==200 then button=1
 elseif frame==210 then button=0
 elseif frame==280 then check(text(2,2,'Saw Local'),'second title');check(wave(true),'second saw waveform');check((a&31)==4,'second volume 4');check(no==0x9c,'second noise envelope 29');check(hi*256+lo==427,'second pitch '..(hi*256+lo));button=2
 elseif frame==290 then button=0
 elseif frame==320 then button=0x80
 elseif frame==330 then button=0
 elseif frame==355 then button=1
 elseif frame==365 then button=0
 elseif frame==430 then check(wave(false),'return to first waveform');check((a&31)==12,'return to first envelope');check(no==0x81,'return to first noise');emu.log(bad and 'ROM_FAIL' or 'ROM_PASS') end
end,emu.eventType.endFrame)
