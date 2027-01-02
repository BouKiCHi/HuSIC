local frame=0
local button=0
local sel=0
local bad=false
local master=-1
local writes=0
local previous=0
local function check(c,m) if not c then bad=true;emu.log('FAIL '..m) else emu.log('OK '..m) end end
emu.addMemoryCallback(function(a,v) sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) if sel==0 then return (v&0xf0)|((~button)&0xf) end return (v&0xf0)|0xf end,emu.callbackType.read,0x1000,0x1000)
emu.addMemoryCallback(function(a,v) master=v end,emu.callbackType.write,0x0801,0x0801)
emu.addMemoryCallback(function(a,v) writes=writes+1 end,emu.callbackType.write,0x0806,0x0806)
emu.addEventCallback(function()
 frame=frame+1
 if frame==40 then button=8
 elseif frame==50 then button=0
 elseif frame==70 then button=8
 elseif frame==80 then button=0
 elseif frame==90 then check(master==0,'paused before PCM'); previous=writes
 elseif frame==115 then check(writes==previous,'no PCM while paused');button=8
 elseif frame==125 then button=0
 elseif frame==145 then check(master==0x99,'MV restored');previous=writes
 elseif frame==205 then check(writes>previous+100,'PCM begins after idle resume');button=8
 elseif frame==215 then button=0
 elseif frame==230 then check(master==0,'paused during PCM');previous=writes
 elseif frame==260 then check(writes==previous,'PCM position frozen');button=8
 elseif frame==270 then button=0
 elseif frame==290 then check(master==0x99,'MV restored during PCM');check(writes>previous+100,'PCM resumes');button=2
 elseif frame==300 then button=0
 elseif frame==320 then check(master==0,'menu mute');previous=writes
 elseif frame==350 then check(writes==previous,'PCM stopped in menu');emu.log(bad and 'ROM_FAIL' or 'ROM_PASS')
 end
end,emu.eventType.endFrame)