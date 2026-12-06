await figma.setCurrentPageAsync(await figma.getNodeByIdAsync('40:2'));
const fg=await figma.getNodeByIdAsync('54:4'),bg=await figma.getNodeByIdAsync('54:3');
const palette={'Rock-rock':'62666E','Rock-rock_smooth':'404A52','Granite-granite':'999B99','Earth-earth':'79502E','Earth-earth_root':'614026','Earth-earth_spongy':'8F643D','Sand-sand':'DBBD70','Coal-coal':'292E26','Firestone-firestone':'C2451F','Gold-gold':'F5BA29','Ore-ore':'A27369','Water-water':'3382C9','Tunnel-tunnel':'29252C','Tunnel-brickback':'403D39','Brick-brick':'928066','Sky':'B3D6F0','Ruby-ruby':'E84265','Amethyst-amethyst':'B775E5'};
const created=[];
for(const t of DATA){
const parent=t.channel==='bg'?bg:fg;
if(parent.children.some(n=>n.getSharedPluginData('openclonk','sourceId')===t.id))continue;
const x=Math.min(...t.polygon.map(p=>p[0])),y=Math.min(...t.polygon.map(p=>p[1]));
const n=figma.createVector();parent.appendChild(n);n.name=t.material+' · '+t.id;
n.vectorPaths=[{windingRule:'NONZERO',data:t.polygon.map((p,i)=>(i?'L ':'M ')+(p[0]-x)+' '+(p[1]-y)).join(' ')+' Z'}];n.x=x;n.y=y;n.strokes=[];
const c=palette[t.material]||'806680';n.fills=[{type:'SOLID',color:{r:parseInt(c.slice(0,2),16)/255,g:parseInt(c.slice(2,4),16)/255,b:parseInt(c.slice(4,6),16)/255}}];
n.setSharedPluginData('openclonk','sourceId',t.id);
n.setSharedPluginData('openclonk','entity',JSON.stringify({...t,_polygon_offset:[x,y]}));created.push(n.id);}
return {created,foregroundCount:fg.children.length,backgroundCount:bg.children.length};
