const root=await figma.getNodeByIdAsync(imported.rootId);
await figma.loadFontAsync({family:'Inter',style:'Regular'});await figma.loadFontAsync({family:'Inter',style:'Bold'});
const created=[],mutated=[];
const paint=hex=>({type:'SOLID',color:{r:parseInt(hex.slice(1,3),16)/255,g:parseInt(hex.slice(3,5),16)/255,b:parseInt(hex.slice(5,7),16)/255}});
const decor=n=>{n.setSharedPluginData('openclonk','entity',JSON.stringify({kind:'decoration'}));created.push(n.id);return n;};
function box(parent,name,x,y,w,h,color,r=0){const n=decor(figma.createRectangle());parent.appendChild(n);n.name=name;n.resize(w,h);n.x=x;n.y=y;n.fills=[paint(color)];n.cornerRadius=r;return n;}
function text(parent,name,value,x,y,w,size,color='#183340',bold=false){const n=decor(figma.createText());parent.appendChild(n);n.name=name;n.fontName={family:'Inter',style:bold?'Bold':'Regular'};n.fontSize=size;n.characters=value;n.textAutoResize='HEIGHT';n.resize(w,100);n.x=x;n.y=y;n.fills=[paint(color)];return n;}
function poly(parent,name,points,color){const n=decor(figma.createVector());parent.appendChild(n);n.name=name;n.vectorPaths=[{windingRule:'NONZERO',data:points.map((p,i)=>(i?'L ':'M ')+p.join(' ')).join(' ')+' Z'}];n.x=Math.min(...points.map(p=>p[0]));n.y=Math.min(...points.map(p=>p[1]));n.fills=[paint(color)];n.strokes=[];return n;}
function route(parent,name,points,color,width){const n=decor(figma.createVector());parent.appendChild(n);n.name=name;n.vectorPaths=[{windingRule:'NONZERO',data:points.map((p,i)=>(i?'L ':'M ')+p.join(' ')).join(' ')}];n.x=Math.min(...points.map(p=>p[0]));n.y=Math.min(...points.map(p=>p[1]));n.fills=[];n.strokes=[paint(color)];n.strokeWeight=width;n.strokeCap='ROUND';n.strokeJoin='ROUND';return n;}
const walk=n=>[n,...('children' in n?n.children.flatMap(walk):[])];
const byId={};for(const n of walk(root)){const raw=n.getSharedPluginData('openclonk','entity');if(!raw)continue;const m=JSON.parse(raw);if(m.id)byId[m.id]=n;if(m.kind==='intent'||m.kind==='object'){n.visible=false;mutated.push(n.id);}}
root.name='City Life / generator input';root.fills=[paint('#E9F2F3')];
const board=figma.createFrame();board.name='CITY LIFE — Castle Coast / map brief';board.resize(12400,3540);board.x=160;board.y=160;board.fills=[paint('#F6F3EC')];board.clipsContent=false;created.push(board.id);board.appendChild(root);root.x=200;root.y=620;
text(board,'Title','CITY LIFE',200,130,6000,170,'#16313D',true);
text(board,'Subtitle','A CASTLE CITY ABOVE THE MINES',210,330,7000,62,'#45616B',true);
text(board,'Scale','12,000 × 2,400  /  SIDE-SCROLLING WORLD',8350,180,3700,58,'#45616B',true);
text(board,'Status','16 castle sites · concept → terrain blockout\nCustom buildings & enemies to be defined',8350,290,3700,50,'#45616B');
const ground=byId.ground;const gm=JSON.parse(ground.getSharedPluginData('openclonk','entity'));const profile=gm.params.profile;
poly(ground,'City plateau',profile.concat([[12000,2400],[0,2400]]),'#B3A58D');
poly(ground,'Deep bedrock',[[0,2200],[1800,2120],[3600,2260],[5900,2200],[8000,2160],[10000,2220],[12000,2160],[12000,2400],[0,2400]],'#8B8D87');
poly(ground,'Sandy coast',profile.filter(p=>p[0]<=1800).concat(profile.filter(p=>p[0]<=1800).slice().reverse().map(([x,y])=>[x,y+75])),'#E2CD95');
const sea=byId.sea;box(sea,'Sea water',0,200,1200,350,'#7CB4C6');
for(let y=240;y<520;y+=70)route(sea,'Water contour',[[60,y],[350,y],[420,y-15],[780,y-15],[880,y],[1140,y]],'#A3CBD5',8);
text(sea,'Sea label','SEA',120,270,650,90,'#234B60',true);text(sea,'Coast label','COASTAL APPROACH',900,-80,800,42,'#45616B',true);
const mines=byId.mines;const mm=JSON.parse(mines.getSharedPluginData('openclonk','entity'));
for(const [i,path] of mm.params.paths.entries())route(mines,'Mine passage '+i,path,'#F3DFC0',95);
for(const [i,[x,floor,w,h]] of mm.params.rooms.entries()){
 const room=decor(figma.createEllipse());mines.appendChild(room);room.name='Mine chamber '+(i+1);room.resize(w,h);room.x=x-w/2;room.y=floor-h;room.fills=[paint('#F3DFC0')];
 text(mines,'Mine label '+i,['COASTAL MINE','ORE CHAMBERS','UNDERCITY ROUTE','CITADEL DEPTHS'][i],x-w/2-80,floor+40,w+250,42,'#51483B',true);
}
text(mines,'Mine mouth','MINE ENTRANCE',1350,1740,1000,46,'#51483B',true);
for(let i=0;i<42;i++){const x=1900+(i*227)%9700,y=1750+(i*113)%530;poly(mines,'Mineral deposit '+i,[[x,y],[x+60,y-22],[x+120,y+5],[x+76,y+33],[x+25,y+24]],['#B57D54','#6F7780','#D5AD55'][i%3]);}
const sky=byId.skyline;
for(let i=0;i<33;i++){
 const x=80+i*296,w=130+(i%4)*35,h=350+(i*137)%680;const bottom=1060-(i*11);
 box(sky,'Future skyscraper '+(i+1),x,bottom-h,w,h,i%2?'#CADBDD':'#BCD1D6');
 for(let yy=bottom-h+40;yy<bottom-30;yy+=65)for(let xx=x+25;xx<x+w-20;xx+=55)box(sky,'Skyline window',xx,yy,13,24,'#E3EDEE');
}
text(sky,'Skyline caption','BACKGROUND SKYLINE  /  non-colliding skyscrapers · future assets',350,30,7000,46,'#6E8992',true);
for(let i=1;i<=5;i++){
 const d=byId['district-'+i];const dm=JSON.parse(d.getSharedPluginData('openclonk','entity'));const width=dm.params.width;
 route(d,'District extent',[[20,55],[width-20,55]],'#90A5A6',5);
 text(d,'District heading',dm.name.toUpperCase(),30,85,width-60,58,'#244553',true);
}
for(let i=1;i<=16;i++){
 const id='castle-'+String(i).padStart(2,'0'),n=byId[id],m=JSON.parse(n.getSharedPluginData('openclonk','entity')),w=m.params.width,h=m.params.height,t=Math.max(36,Math.min(84,w*.15)),top=h*.34;
 const c=i===16?'#8B687B':i%4===0?'#B99A78':'#C1AD8C';
 box(n,'Main hall',0,top,w,h-top,c);box(n,'West tower',0,32,t,h-32,c);box(n,'East tower',w-t,32,t,h-32,c);
 route(n,'Masonry foundation',[[-16,h+7],[w+16,h+7]],'#6D6C63',14);
 for(const [x,ww,yy] of [[0,t,16],[w-t,t,16],[t,w-2*t,top-16]])for(let j=0;j<Math.max(1,Math.floor(ww/32));j++)box(n,'Battlement',x+j*32,yy,16,22,c);
 const door=Math.max(32,Math.min(76,w*.15));box(n,'Main gate',w/2-door/2,h-80,door,80,'#4D5354',door/2);
 for(let y=100;y<h-100;y+=130){box(n,'West arrow slit',t/2-5,y,10,30,'#6F6B61');box(n,'East arrow slit',w-t/2-5,y,10,30,'#6F6B61');}
 for(let y=top+75;y<h-120;y+=130)route(n,'Gallery level',[[t,y],[w-t,y]],'#8B806E',5);
 route(n,'Flagpole',[[t/2,12],[t/2,-70]],'#4C6470',6);poly(n,'Castle banner',[[t/2,-70],[t/2+65,-56],[t/2,-38]],'#BD6652');
 text(n,'Castle ID','C'+String(i).padStart(2,'0'),-40,-150,w+80,62,'#274451',true);
 // Future enemy glyphs are separate from buildable masonry.
 const f=byId[id+'-future'];
 for(const ex of [t/2,w-t/2]){const head=decor(figma.createEllipse());f.appendChild(head);head.name='Enemy placeholder / type TBD';head.resize(20,20);head.x=ex-10;head.y=top-78;head.fills=[paint('#B9594E')];route(f,'Enemy silhouette',[[ex,top-58],[ex,top-30],[ex-15,top-10],[ex,top-30],[ex+15,top-10]],'#B9594E',7);}
 if(i===16)text(n,'Citadel note','GRAND CITADEL\nTall towers · galleries · grand gate',-110,h+80,w+220,48,'#584451',true);
}
const footer=figma.createAutoLayout('HORIZONTAL');board.appendChild(footer);footer.name='Legend and implementation status';footer.x=200;footer.y=3100;footer.itemSpacing=160;footer.fills=[];created.push(footer.id);
for(const [title,body,color] of [['01  FOREGROUND','16 small, medium and large castles.\nMasonry blockouts generated now.','#B99A78'],['02  BACKGROUND','Modern skyscrapers behind the city.\nCustom parallax scenery: TO DEFINE.','#BCD1D6'],['03  UNDERGROUND','Coastal mines, mineral chambers,\nand a continuous undercity route.','#D8BA83'],['04  FUTURE OBJECTS','Red rooftop figures = enemy intent.\nTypes, AI and castle assets: TO DEFINE.','#BD6652']]){
 const card=figma.createAutoLayout('VERTICAL');footer.appendChild(card);card.name=title;card.itemSpacing=25;card.paddingLeft=35;card.paddingRight=35;card.paddingTop=30;card.paddingBottom=30;card.resize(2820,300);card.primaryAxisSizingMode='AUTO';card.counterAxisSizingMode='FIXED';card.fills=[paint('#ECE8DE')];created.push(card.id);
 const a=text(card,'Legend title',title,0,0,2700,50,color,true);const b=text(card,'Legend description',body,0,0,2700,44,'#45616B');
}
figma.viewport.scrollAndZoomIntoView([board]);
return {rootId:root.id,boardId:board.id,pageId:figma.currentPage.id,castleCount:16,worldSize:[12000,2400],createdNodeIds:[...imported.createdNodeIds,...created],mutatedNodeIds:mutated};
