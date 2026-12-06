await figma.setCurrentPageAsync(await figma.getNodeByIdAsync('40:2'));
await figma.loadFontAsync({family:'Inter',style:'Regular'});
await figma.loadFontAsync({family:'Inter',style:'Bold'});
const objects=await figma.getNodeByIdAsync('54:5'),labels=await figma.getNodeByIdAsync('54:6');
const created=[];
const paint=hex=>({type:'SOLID',color:{r:parseInt(hex.slice(0,2),16)/255,g:parseInt(hex.slice(2,4),16)/255,b:parseInt(hex.slice(4,6),16)/255}});
function text(parent,name,value,x,y,w,size=28,color='173440'){
 const n=figma.createText();parent.appendChild(n);n.name=name;n.fontName={family:'Inter',style:'Regular'};n.fontSize=size;n.characters=value;n.textAutoResize='HEIGHT';n.resize(w,100);n.x=x;n.y=y;n.fills=[paint(color)];created.push(n.id);return n;
}
function marker(id,name,x,y,color,details,inventory={}){
 const f=figma.createFrame();objects.appendChild(f);f.name=name;f.resize(20,28);f.x=x-10;f.y=y-28;f.fills=[];f.clipsContent=false;created.push(f.id);
 f.setSharedPluginData('openclonk','runtimeObject',JSON.stringify({id,name,position:[x,y],...details,inventory}));
 const n=figma.createEllipse();f.appendChild(n);n.name='Placement marker';n.resize(20,28);n.fills=[paint(color)];n.strokes=[paint('FFFFFF')];n.strokeWeight=2;created.push(n.id);
 if(Object.keys(inventory).length){const inv=figma.createFrame();f.appendChild(inv);inv.name='Inventory (expand in Layers)';inv.resize(360,200);inv.fills=[];inv.visible=false;created.push(inv.id);let yy=0;for(const [def,count]of Object.entries(inventory)){text(inv,def+' × '+count,def+' × '+count,0,yy,350,24);yy+=32;}}
 return f;
}
const DATA=PAYLOAD;
marker('merchant','Businessman · ore buyer',1870,1404,'28506E',{definition:'Clonk',groundSearchStart:1000,invincible:true,dialogue:'CityMerchant',prices:{Ruby:10,Amethyst:10,Ore:3,Nugget:5,Coal:2}});
text(labels,'Merchant','BUSINESSMAN\nSell mined resources here',1550,1170,520,30);
marker('player','Player start · Clonk',1850,1050,'258766',{definition:'Clonk',fallsToGround:true},{Shovel:1,Pickaxe:1,Hammer:1,Sword:1,GrappleBow:1});
text(labels,'Player spawn','PLAYER START',1590,980,480,30);
marker('daylight','Time · noon, cycle stopped',24,24,'E4B83D',{definition:'Time',setup:{SetTime:720,SetCycleSpeed:0}});
for(const c of DATA.castles){
 const count=c.reward/10;
 for(let i=0;i<count;i++)marker(c.id+'/guard-'+(i+1),c.name+' · Guard '+(i+1)+' · 10 gold',c.x+Math.floor(c.w/2)+(i-Math.floor(count/2))*24,c.floor-12,'BC403B',{definition:'Clonk',owner:-1,reward:10,castle:c.id,AI:{home:[c.x+Math.floor(c.w/2)+(i-Math.floor(count/2))*24,c.floor-20],guardRange:[c.x-100,c.floor-160,c.w+200,220],maxAggroDistance:450}},{Sword:1,Shield:1});
 text(labels,c.id+' reward',c.name.split(' / ')[0]+' · '+count+' GUARDS\n'+c.reward+' GOLD TOTAL',c.x-30,Math.max(70,c.y-100),Math.max(360,c.w+60),28);
}
for(const [i,p]of DATA.plots.entries()){
 const outline=figma.createRectangle();labels.appendChild(outline);outline.name='P'+(i+1)+' · available building bounds';outline.resize(p.w,260);outline.x=p.x;outline.y=p.y-260;outline.fills=[{...paint('80CD9C'),opacity:.12}];outline.strokes=[paint('2A9B68')];outline.strokeWeight=4;outline.dashPattern=[12,8];created.push(outline.id);
 marker(p.id+'/supplies','P'+(i+1)+' · Building supply chest',p.x+30,p.y,'BE873D',{definition:'Chest',groundSearchStart:p.y-80},{Hammer:1,Wood:80,Rock:60,Metal:40});
 text(labels,p.id+' rules','P'+(i+1)+' · BUILD HERE\n20 / 50 / 70 pieces\n10 / 40 / 60 gold\nBuyer arrives on completion',p.x+15,p.y-245,p.w-30,27,'236247');
 outline.setSharedPluginData('openclonk','trigger',JSON.stringify({plot:p.id,oneSalePerPlot:true,buyer:'Clonk',on:'OnConstructionFinished',buildings:{WoodenCabin:{Wood:12,Rock:8,reward:10},Windmill:{Wood:25,Rock:15,Metal:10,reward:40},ToolsWorkshop:{Wood:30,Rock:20,Metal:20,reward:60}},payment:'Marked Nugget drops; each adds 1 wealth when collected'}));
}
text(labels,'Layer guide','GENERATED SCENARIO DETAILS\n977 editable terrain polygons · 40 guards · 4 supply chests\n\nToggle this frame’s eye to reveal the original map underneath.\nExpand the object markers to inspect inventories.\nBackground material polygons are retained in a hidden sublayer.\n\nRuby 10 · Amethyst 10 · Iron ore 3 · Nugget 5 · Coal 2\nBuyers and payment drops are created during play.\nDiamonds and custom skyline assets are not implemented.\n\nMaterial colors show source polygons. Native texture/chunk edges\nand ground-snapped object positions are resolved in OpenClonk.',180,130,2350,36);
const status=await figma.getNodeByIdAsync('41:90');for(const seg of status.getStyledTextSegments(['fontName']))await figma.loadFontAsync(seg.fontName);status.characters='12 castles · 4 construction plots · playable jobs\nOriginal + generated layers: toggle independently';
const original=await figma.getNodeByIdAsync('41:2');original.visible=true;
const root=await figma.getNodeByIdAsync('54:2');root.visible=true;
figma.currentPage.selection=[root];figma.viewport.scrollAndZoomIntoView([root]);
return {created,objectMarkers:objects.children.length,labels:labels.children.length,generatedLayer:root.id,originalLayer:original.id};
