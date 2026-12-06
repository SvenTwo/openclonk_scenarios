await figma.setCurrentPageAsync(await figma.getNodeByIdAsync('40:2'));
await figma.loadFontAsync({family:'Inter',style:'Regular'});await figma.loadFontAsync({family:'Inter',style:'Bold'});
const root=await figma.getNodeByIdAsync('41:2');const board=await figma.getNodeByIdAsync('41:86');
const created=[],mutated=[];
const paint=hex=>({type:'SOLID',color:{r:parseInt(hex.slice(1,3),16)/255,g:parseInt(hex.slice(3,5),16)/255,b:parseInt(hex.slice(5,7),16)/255}});
const decor=n=>{n.setSharedPluginData('openclonk','entity',JSON.stringify({kind:'decoration'}));created.push(n.id);return n;};
function box(parent,name,x,y,w,h,color,r=0){const n=decor(figma.createRectangle());parent.appendChild(n);n.name=name;n.resize(w,h);n.x=x;n.y=y;n.fills=[paint(color)];n.cornerRadius=r;return n;}
function text(parent,name,value,x,y,w,size,color='#183340',bold=false){const n=decor(figma.createText());parent.appendChild(n);n.name=name;n.fontName={family:'Inter',style:bold?'Bold':'Regular'};n.fontSize=size;n.characters=value;n.textAutoResize='HEIGHT';n.resize(w,100);n.x=x;n.y=y;n.fills=[paint(color)];return n;}
function poly(parent,name,points,color){const n=decor(figma.createVector());parent.appendChild(n);n.name=name;n.vectorPaths=[{windingRule:'NONZERO',data:points.map((p,i)=>(i?'L ':'M ')+p.join(' ')).join(' ')+' Z'}];n.x=Math.min(...points.map(p=>p[0]));n.y=Math.min(...points.map(p=>p[1]));n.fills=[paint(color)];n.strokes=[];return n;}
function route(parent,name,points,color,width){const n=decor(figma.createVector());parent.appendChild(n);n.name=name;n.vectorPaths=[{windingRule:'NONZERO',data:points.map((p,i)=>(i?'L ':'M ')+p.join(' ')).join(' ')}];n.x=Math.min(...points.map(p=>p[0]));n.y=Math.min(...points.map(p=>p[1]));n.fills=[];n.strokes=[paint(color)];n.strokeWeight=width;n.strokeCap='ROUND';n.strokeJoin='ROUND';return n;}

const changes=[{"id": "ground", "kind": "region", "name": "Coastal city plateau", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "profile": [[0, 1900], [600, 1880], [1200, 1770], [1800, 1410], [2200, 1310], [4200, 1270], [6200, 1210], [8200, 1140], [10000, 1080], [12000, 1020]], "water_level": 1650, "geology_clusters": [{"id": "coal-basin", "x": 2000, "y": 1580, "width": 1000, "height": 600, "count": 17, "materials": ["Coal-coal", "Coal-coal", "Firestone-firestone"]}, {"id": "iron-lode", "x": 3900, "y": 1440, "width": 900, "height": 700, "count": 15, "materials": ["Ore-ore", "Ore-ore", "Coal-coal"]}, {"id": "deep-carbon", "x": 5600, "y": 1690, "width": 900, "height": 600, "count": 10, "materials": ["Coal-coal", "Coal-coal", "Gold-gold"]}, {"id": "eastern-ore", "x": 7400, "y": 1360, "width": 1100, "height": 800, "count": 19, "materials": ["Ore-ore", "Ore-ore", "Firestone-firestone"]}, {"id": "firestone-pocket", "x": 9300, "y": 1590, "width": 650, "height": 700, "count": 11, "materials": ["Firestone-firestone", "Firestone-firestone", "Coal-coal"]}, {"id": "citadel-gold", "x": 10800, "y": 1340, "width": 1000, "height": 850, "count": 12, "materials": ["Gold-gold", "Gold-gold", "Ore-ore"]}]}, "intent": "Long coastal city terrace with separated geology provinces: coal near the coast, iron below the Old Quarter, deep carbon beds, eastern ore, a firestone pocket, and gold below the citadel. Quiet stretches separate dense deposits.", "city_recipe": "coast"}, {"id": "mines", "kind": "region", "name": "02 / Coastal mines & undercity", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "paths": [[[1570, 1500], [2100, 1740], [2600, 2010], [3300, 1690], [4000, 1850], [4800, 2130], [5500, 1740], [6300, 1930], [7100, 1670], [8000, 2030], [8700, 1770], [9500, 2140], [10300, 1840], [11100, 1990], [11500, 1700]], [[2600, 2010], [3000, 2200], [3900, 2180], [4000, 1850]], [[5500, 1740], [5700, 1540], [6400, 1480], [7100, 1670]], [[8000, 2030], [8200, 2240], [9100, 2260], [9500, 2140]], [[10300, 1840], [10500, 1570], [11100, 1500], [11500, 1700]]], "rooms": [[2500, 2130, 560, 300], [4800, 2260, 700, 320], [6300, 1590, 580, 240], [8000, 2190, 650, 330], [11100, 2140, 720, 320]]}, "intent": "Undulating mine spine with high galleries, deep chambers and branching loops. Connect all chambers; leave solid roof beneath the city plots. Rich deposits occur in distinct geology provinces rather than a repeating mineral stripe.", "city_recipe": "mine"}, {"id": "building-plot-1", "kind": "region", "name": "P1 / Open player building plot", "x": 3390, "y": 1018, "city_recipe": "building-plot", "params": {"width": 440, "height": 300, "surface_y": 260}, "intent": "Keep this plot free of prebuilt castles and scenery. Level soil surface and open headroom for player-built houses. Builder gameplay is planned, not implemented."}, {"id": "building-plot-2", "kind": "region", "name": "P2 / Open player building plot", "x": 5510, "y": 959, "city_recipe": "building-plot", "params": {"width": 430, "height": 300, "surface_y": 260}, "intent": "Keep this plot free of prebuilt castles and scenery. Level soil surface and open headroom for player-built houses. Builder gameplay is planned, not implemented."}, {"id": "building-plot-3", "kind": "region", "name": "P3 / Open player building plot", "x": 7900, "y": 880, "city_recipe": "building-plot", "params": {"width": 500, "height": 300, "surface_y": 260}, "intent": "Keep this plot free of prebuilt castles and scenery. Level soil surface and open headroom for player-built houses. Builder gameplay is planned, not implemented."}, {"id": "building-plot-4", "kind": "region", "name": "P4 / Open player building plot", "x": 9210, "y": 832, "city_recipe": "building-plot", "params": {"width": 560, "height": 300, "surface_y": 260}, "intent": "Keep this plot free of prebuilt castles and scenery. Level soil surface and open headroom for player-built houses. Builder gameplay is planned, not implemented."}];

const walk=n=>[n,...('children' in n?n.children.flatMap(walk):[])];
const metadata=n=>{const raw=n.getSharedPluginData('openclonk','entity');return raw?JSON.parse(raw):{};};
const all=walk(root),byId={};for(const n of all){const m=metadata(n);if(m.id)byId[m.id]=n;}
for(const id of ['castle-04','castle-08','castle-12','castle-14']){const n=byId[id];const m=metadata(n);m.export=false;n.setSharedPluginData('openclonk','entity',JSON.stringify(m));n.visible=false;mutated.push(n.id);}
for(const m of changes){
 let n=byId[m.id];
 if(!n){n=figma.createFrame();root.appendChild(n);n.x=m.x;n.y=m.y;n.resize(m.params.width,m.params.height);n.fills=[];n.clipsContent=false;created.push(n.id);byId[m.id]=n;}
 const prev=metadata(n);n.setSharedPluginData('openclonk','entity',JSON.stringify({...m,_frame_size:prev._frame_size||[n.width,n.height]}));n.name=m.name;mutated.push(n.id);
 for(const child of n.children){const cm=metadata(child);if(cm.kind==='intent'){for(const seg of child.getStyledTextSegments(['fontName']))await figma.loadFontAsync(seg.fontName);child.characters=m.intent;mutated.push(child.id);}}
 if(m.city_recipe==='building-plot'){
  for(const child of [...n.children])if(metadata(child).kind==='decoration')child.remove();
  const area=box(n,'Reserved buildable space',0,0,m.params.width,260,'#D7E8D2',8);area.fills=[{...paint('#B5D5AB'),opacity:.6}];area.strokes=[paint('#548368')];area.strokeWeight=7;area.dashPattern=[18,12];
  route(n,'Level building ground',[[0,260],[m.params.width,260]],'#548368',14);
  text(n,'Plot label',m.id.replace('building-plot-','P')+' / BUILD HERE',20,80,m.params.width-40,44,'#345E44',true);
  text(n,'Plot width',m.params.width+' px free',20,160,m.params.width-40,36,'#345E44');
 }
}
const mines=byId.mines,mm=metadata(mines);
for(const c of [...mines.children])if(metadata(c).kind==='decoration')c.remove();
for(const [i,path] of mm.params.paths.entries())route(mines,'Undulating mine route '+i,path,'#F3DFC0',95);
for(const [i,[x,floor,w,h]] of mm.params.rooms.entries()){
 const n=decor(figma.createEllipse());mines.appendChild(n);n.name='Mine chamber '+i;n.resize(w,h);n.x=x-w/2;n.y=floor-h;n.fills=[paint('#F3DFC0')];
 text(mines,'Chamber label '+i,['COASTAL DEPTHS','LOWER IRON CHAMBER','HIGH GALLERY','EASTERN DEPTHS','CITADEL MINE'][i],x-w/2-30,floor+35,w+150,38,'#51483B',true);
}
text(mines,'Mine mouth','MINE ENTRANCE',1320,1670,950,44,'#51483B',true);
for(const [i,c] of metadata(byId.ground).params.geology_clusters.entries()){
 const colors=['#5E6564','#9C715A','#5E6564','#A37D60','#BE7050','#C4A14B'];
 for(let j=0;j<c.count;j++){
  const x=c.x+50+(j*137+i*31)%(c.width-140),y=c.y+60+(j*83+i*17)%(c.height-140);
  poly(mines,c.id+' deposit '+j,[[x,y],[x+50,y-20],[x+105,y+10],[x+60,y+35],[x+15,y+20]],colors[i]);
 }
 text(mines,c.id+' label',c.id.toUpperCase().replaceAll('-',' '),c.x,c.y-70,c.width,40,colors[i],true);
}
for(const n of board.findAllWithCriteria({types:['TEXT']})){
 let value=null;
 if(n.name==='Status')value='12 castles + 4 open building plots\nBuilder / miner jobs planned';
 if(n.name==='Legend description'&&n.characters.startsWith('16 small'))value='12 retained castles and 4 open plots.\nBuild your own houses between them.';
 if(value!==null){for(const seg of n.getStyledTextSegments(['fontName']))await figma.loadFontAsync(seg.fontName);n.characters=value;mutated.push(n.id);}
}
await board.screenshot({scale:.22});
return {rootId:root.id,boardId:board.id,createdNodeIds:created,mutatedNodeIds:mutated,plots:4,activeCastles:12};
