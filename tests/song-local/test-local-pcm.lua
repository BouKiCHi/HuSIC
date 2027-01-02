local frame,button,sel,ch=0,0,0,0
local counts={};local bad=false
local function check(c,m) if not c then bad=true;emu.log('FAIL '..m) else emu.log('OK '..m) end end
emu.addMemoryCallback(function(a,v)sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v)if sel==0 then return(v&0xf0)|((~button)&0xf)elseif sel==1 then return(v&0xf0)|((~(button>>4))&0xf)end return(v&0xf0)|0xf end,emu.callbackType.read,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) ch=v&7 end,emu.callbackType.write,0x0800,0x0800)
emu.addMemoryCallback(function(a,v) if ch==5 then counts[v&31]=(counts[v&31] or 0)+1 end end,emu.callbackType.write,0x0806,0x0806)
local function peak()local v,n=-1,0;for k,c in pairs(counts) do if c>n then v,n=k,c end end;return v,n end
local first
emu.addEventCallback(function()
 frame=frame+1
 if frame==40 then button=1 elseif frame==50 then button=0
 elseif frame==101 then counts={}
 elseif frame==120 then local v,n=peak();first=v;check(n>100,'first PCM writes '..n..' value '..v);button=8
 elseif frame==130 then button=0;counts={}
 elseif frame==155 then local v,n=peak();check(n==0,'pause no writes');button=8
 elseif frame==165 then button=0
 elseif frame==176 then local v,n=peak();check(n>100 and v==first,'resume same sample');button=2
 elseif frame==186 then button=0
 elseif frame==220 then button=0x20
 elseif frame==230 then button=0
 elseif frame==260 then button=1
 elseif frame==270 then button=0
 elseif frame==321 then counts={}
 elseif frame==340 then local v,n=peak();check(n>100 and v~=first,'second PCM different '..v..' from '..first);emu.log(bad and 'ROM_FAIL' or 'ROM_PASS') end
end,emu.eventType.endFrame)
