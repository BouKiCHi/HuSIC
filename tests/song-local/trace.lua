local target=TARGET
local frame,button,sel,ch=0,0,0,0
local start=nil;local states={};for i=0,5 do states[i]={0,0,0,0,0,0} end
emu.addMemoryCallback(function(a,v)sel=v&3 end,emu.callbackType.write,0x1000,0x1000)
emu.addMemoryCallback(function(a,v)if sel==0 then return(v&0xf0)|((~button)&0xf)elseif sel==1 then return(v&0xf0)|((~(button>>4))&0xf)end return(v&0xf0)|0xf end,emu.callbackType.read,0x1000,0x1000)
emu.addMemoryCallback(function(a,v)ch=v&7 end,emu.callbackType.write,0x0800,0x0800)
emu.addMemoryCallback(function(a,v) if ch<=5 then states[ch][a-0x0801]=v;if a==0x0802 and ch==0 and not start and frame>=40 then start=frame end end end,emu.callbackType.write,0x0802,0x0805)
emu.addMemoryCallback(function(a,v)if ch<=5 then states[ch][5]=(states[ch][5]*33+v)%65521 end end,emu.callbackType.write,0x0806,0x0806)
emu.addMemoryCallback(function(a,v)if ch<=5 then states[ch][6]=v end end,emu.callbackType.write,0x0807,0x0807)
emu.addEventCallback(function()
 frame=frame+1
 if target==0 then if frame==40 then button=1 elseif frame==50 then button=0 end
 else if frame==40 then button=0x20 elseif frame==50 then button=0 elseif frame==75 then button=1 elseif frame==85 then button=0 end end
 if start and frame>=start+6 and frame<start+126 then local row={} for i=0,5 do for j=1,6 do row[#row+1]=states[i][j] end end;emu.log('TRACE '..table.concat(row,',')) end
 if start and frame==start+126 then emu.log('ROM_PASS') end
end,emu.eventType.endFrame)