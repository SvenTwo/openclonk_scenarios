await figma.setCurrentPageAsync(await figma.getNodeByIdAsync('40:2'));
/* Append: return ocExportWorld(await figma.getNodeByIdAsync(ROOT_ID));
 * Use with Figma Plugin API or staging use_figma after loading its skills.
 * This is a snapshot, not a screenshot: edited vector geometry and transforms win.
 */
function ocExportWorld(root) {
  if (!root) throw new Error('Scenario root not found');
  function visit(node) {
    const out = {id:node.id, name:node.name, type:node.type};
    const entity = node.getSharedPluginData('openclonk','entity');
    if (entity) out.sharedPluginData = {openclonk:{entity}};
    if ('relativeTransform' in node) out.relativeTransform = node.relativeTransform;
    if ('width' in node) {out.width=node.width;out.height=node.height;}
    if ('vectorPaths' in node) out.vectorPaths=node.vectorPaths;
    if ('characters' in node) out.characters=node.characters;
    if ('children' in node) out.children=node.children.map(visit);
    return out;
  }
  return {format:'openclonk-figma-snapshot',version:1,root:visit(root)};
}

/* Append: const imported = await ocImportWorld(WORLD, {rootId: OPTIONAL_EXISTING_ROOT_ID});
 * This materializes a resolved world as editable Figma Design nodes.
 * Root replacement is explicit. expectedSnapshot enables optimistic concurrency;
 * pass JSON.stringify(ocExportWorld(existingRoot)) from the prior snapshot.
 * Load export.js first when using expectedSnapshot. Existing root is retained as
 * a hidden backup, so an interrupted import never destroys the previous design.
 */
async function ocImportWorld(world, options={}) {
  if (figma.editorType !== 'figma') throw new Error('World hierarchy needs Figma Design');
  const previous = options.rootId ? await figma.getNodeByIdAsync(options.rootId) : null;
  if (options.rootId && !previous) throw new Error('Existing root not found');
  if (previous && options.expectedSnapshot !== undefined &&
      JSON.stringify(ocExportWorld(previous)) !== JSON.stringify(JSON.parse(options.expectedSnapshot)))
    throw new Error('Design changed since snapshot; read and reconcile before importing');
  if (previous && options.expectedSnapshot === undefined)
    throw new Error('Replacing a root requires expectedSnapshot');
  await figma.loadFontAsync({family:'Inter',style:'Regular'});
  const root=figma.createFrame();root.name=world.title || world.id;
  root.resize(world.width,world.height);root.clipsContent=false;
  root.x=previous ? previous.x : 160;root.y=previous ? previous.y : 160;
  root.fills=[{type:'SOLID',color:{r:0.70,g:0.84,b:0.94}}];
  const rootMeta={...world,kind:'scenario'};delete rootMeta.nodes;
  root.setSharedPluginData('openclonk','entity',JSON.stringify(rootMeta));
  const ids={};
  const createdNodeIds=[root.id];
  const intentNodes={};
  // Ownership groups cannot reproduce every global terrain interleaving. Sort
  // local siblings by their earliest terrain operation, with objects last.
  function firstTerrainOrder(entity) {
    if(entity.kind==='terrain') return entity.order || 0;
    let order=Infinity;
    for(const child of entity.children || []) order=Math.min(order,firstTerrainOrder(child));
    return order;
  }
  function visualOrder(entities) {
    return [...entities].sort((a,b)=> {
      const ao=firstTerrainOrder(a),bo=firstTerrainOrder(b);
      if(ao!==bo) return ao<bo ? -1 : 1;
      // Keep non-terrain presentation order stable; material ordering uses IDs.
      if(ao===Infinity) return 0;
      return a.id<b.id ? -1 : a.id>b.id ? 1 : 0;
    });
  }
  const palette={"Rock-rock":[0.38,0.4,0.43],"Rock-rock_smooth":[0.25,0.29,0.32],"Granite-granite":[0.55,0.56,0.55],"Earth-earth":[0.47,0.31,0.18],"Earth-earth_root":[0.38,0.25,0.15],"Earth-earth_spongy":[0.56,0.39,0.24],"Sand-sand":[0.86,0.74,0.44],"SandDry-sand":[0.92,0.83,0.59],"Coal-coal":[0.16,0.18,0.15],"Firestone-firestone":[0.76,0.27,0.12],"Gold-gold":[0.96,0.73,0.16],"Ore-ore":[0.54,0.33,0.26],"Lava-lava_red":[1,0.35,0.03],"DuroLava-lava_red":[1,0.25,0.02],"Water-water":[0.2,0.51,0.79],"Tunnel-tunnel":[0.15,0.16,0.19],"Brick-brick":[0.57,0.5,0.4]};
  try {
    function add(entity,parent) {
      const kind=entity.kind;let node;let polygonOffset=[0,0];
      const meta={...entity};delete meta.children;
      if (kind==='terrain') {
        if (!Array.isArray(entity.polygon) || entity.polygon.length<3)
          throw new Error('Terrain needs polygon: '+entity.id);
        polygonOffset=[Math.min(...entity.polygon.map(p=>p[0])),Math.min(...entity.polygon.map(p=>p[1]))];
        // Figma normalizes vector paths to their bounding-box origin. Keep that
        // origin in the transform and store its inverse for a lossless snapshot.
        meta._polygon_offset=polygonOffset;
        node=figma.createVector();
        node.vectorPaths=[{windingRule:'NONZERO',data:entity.polygon.map((p,i)=>(i?'L ':'M ')+(p[0]-polygonOffset[0])+' '+(p[1]-polygonOffset[1])).join(' ')+' Z'}];
        const c=entity.operation==='clear' ? [.15,.16,.19] : (palette[entity.material] || [.5,.4,.5]);
        node.fills=[{type:'SOLID',color:{r:c[0],g:c[1],b:c[2]}}];
        node.strokes=[];if(entity.channel==='bg') node.visible=false;
      } else if (kind==='object' || kind==='anchor') {
        node=figma.createEllipse();node.resize(12,12);
        node.fills=[{type:'SOLID',color:{r:kind==='object'?.22:.95,g:.65,b:.23}}];
        meta.marker_offset=[6,6];
      } else if (kind==='annotation') {
        node=figma.createText();node.fontName={family:'Inter',style:'Regular'};
        node.characters=entity.text || '';node.fontSize=16;
      } else {
        node=figma.createFrame();node.clipsContent=false;
        node.resize(Math.max(1,entity.width || entity.params?.width || world.width),
                    Math.max(1,entity.height || entity.params?.height || world.height));
        node.fills=[];
      }
      createdNodeIds.push(node.id);
      parent.appendChild(node);node.name=entity.name || entity.definition || entity.id;
      const p=entity.position || [0,0];
      node.x=(entity.x||0)+polygonOffset[0]+((kind==='object'||kind==='anchor')?p[0]-6:0);
      node.y=(entity.y||0)+polygonOffset[1]+((kind==='object'||kind==='anchor')?p[1]-6:0);
      if(kind==='region') meta._frame_size=[node.width,node.height];
      node.setSharedPluginData('openclonk','entity',JSON.stringify(meta));
      ids[entity.id]=node.id;
      for(const child of visualOrder(entity.children || [])) add(child,node);
      if(kind==='region' && entity.intent) {
        const text=figma.createText();createdNodeIds.push(text.id);intentNodes[entity.id]=text.id;
        text.fontName={family:'Inter',style:'Regular'};
        text.characters=entity.intent;text.fontSize=14;node.appendChild(text);
        text.x=0;text.y=-24;text.name='Intent — '+entity.id;
        text.setSharedPluginData('openclonk','entity',JSON.stringify({kind:'intent',target:entity.id}));
      }
    }
    for(const entity of visualOrder(world.nodes)) add(entity,root);
    if(previous){previous.visible=false;previous.name+=' [previous revision]';}
    figma.viewport.scrollAndZoomIntoView([root]);
    return {rootId:root.id,entityNodes:ids,intentNodes,createdNodeIds,
      previousRootId:previous?.id || null,
      previewLimitations:['Ownership groups can prevent global terrain draw-order interleaving; use the compiled preview for exact material composition.']};
  } catch(error) {
    root.remove();throw error;
  }
}

const imported = await ocImportWorld({"version": 1, "id": "city-life", "title": "City Life — Castle Coast", "width": 12000, "height": 2400, "map_zoom": 4, "spawn": [1850, 1050], "definition_groups": ["Objects.ocd"], "validation": {"survival_frames": 45}, "nodes": [{"id": "ground", "kind": "region", "name": "Coastal city plateau", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "profile": [[0, 1900], [600, 1880], [1200, 1770], [1800, 1410], [2200, 1310], [4200, 1270], [6200, 1210], [8200, 1140], [10000, 1080], [12000, 1020]], "water_level": 1650}, "intent": "Sea on the left, a steep coastal rise, then a long gently ascending city terrace. Mixed earth, rock, granite and mineral deposits underneath. Preserve a continuous ground route.", "city_recipe": "coast"}, {"id": "sea", "kind": "region", "name": "01 / Sea & coastal approach", "x": 0, "y": 1450, "params": {"width": 1500, "height": 650}, "intent": "Open sea and a sandy approach at the foot of the cliffs. Starting boundary from the sketch."}, {"id": "mines", "kind": "region", "name": "02 / Coastal mines & undercity", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "paths": [[[1570, 1500], [1850, 1650], [2500, 1910], [3500, 2020]], [[3500, 2020], [4800, 2050], [6400, 2100]], [[3500, 2020], [3100, 1780], [2800, 1650]], [[6400, 2100], [8200, 2030], [10000, 2090]], [[10000, 2090], [10800, 1910], [11400, 1830]]], "rooms": [[2500, 2040, 540, 260], [4800, 2210, 650, 300], [8000, 2200, 680, 330], [11100, 2050, 700, 300]]}, "intent": "A coastal mine mouth beneath the city connects to ore chambers and a long undercity route. Later links to castle cellars. Mining machinery and transport objects: TO DEFINE.", "city_recipe": "mine"}, {"id": "skyline", "kind": "region", "name": "Backdrop / Skyscraper skyline", "x": 1800, "y": 180, "params": {"width": 10000, "height": 1150}, "intent": "Distant modern skyscrapers behind the medieval castle foreground. Non-colliding parallax scenery. Custom skyline assets and rendering: TO DEFINE.", "export": false}, {"id": "district-1", "kind": "region", "name": "03 / Harbour Ward", "x": 1750, "y": 0, "params": {"width": 1550, "height": 1450}, "intent": "Small defensive castles overlook the sea and mine approach.", "children": [{"id": "castle-01", "kind": "region", "name": "C01 / Small castle", "x": 350, "y": 1120, "params": {"width": 200, "height": 190}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-01-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 200, "height": 190}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-02", "kind": "region", "name": "C02 / Small castle", "x": 790, "y": 1074, "params": {"width": 280, "height": 230}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-02-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 280, "height": 230}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-03", "kind": "region", "name": "C03 / Medium castle", "x": 1190, "y": 973, "params": {"width": 310, "height": 320}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-03-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 310, "height": 320}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-2", "kind": "region", "name": "04 / Old Quarter", "x": 3300, "y": 0, "params": {"width": 2200, "height": 1450}, "intent": "Close-set small and medium castles; streets and courtyards between them.", "children": [{"id": "castle-04", "kind": "region", "name": "C04 / Small castle", "x": 200, "y": 1068, "params": {"width": 220, "height": 210}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-04-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 220, "height": 210}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-05", "kind": "region", "name": "C05 / Large castle", "x": 620, "y": 820, "params": {"width": 520, "height": 450}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-05-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 520, "height": 450}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-06", "kind": "region", "name": "C06 / Small castle", "x": 1360, "y": 1028, "params": {"width": 240, "height": 230}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-06-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 240, "height": 230}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-07", "kind": "region", "name": "C07 / Medium castle", "x": 1750, "y": 898, "params": {"width": 400, "height": 340}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-07-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 400, "height": 340}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-3", "kind": "region", "name": "05 / Crown Ward", "x": 5500, "y": 0, "params": {"width": 2400, "height": 1450}, "intent": "A large stronghold anchors a chain of medium castles and watchtowers.", "children": [{"id": "castle-08", "kind": "region", "name": "C08 / Small castle", "x": 100, "y": 979, "params": {"width": 250, "height": 240}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-08-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 250, "height": 240}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-09", "kind": "region", "name": "C09 / Large castle", "x": 520, "y": 669, "params": {"width": 600, "height": 540}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-09-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 600, "height": 540}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-10", "kind": "region", "name": "C10 / Small castle", "x": 1370, "y": 966, "params": {"width": 240, "height": 220}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-10-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 240, "height": 220}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-11", "kind": "region", "name": "C11 / Medium castle", "x": 1810, "y": 799, "params": {"width": 420, "height": 360}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-11-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 420, "height": 360}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-4", "kind": "region", "name": "06 / East Ramparts", "x": 7900, "y": 0, "params": {"width": 2600, "height": 1450}, "intent": "Repeated fortifications and larger castles rise toward the eastern high ground.", "children": [{"id": "castle-12", "kind": "region", "name": "C12 / Small castle", "x": 130, "y": 880, "params": {"width": 280, "height": 260}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-12-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 280, "height": 260}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-13", "kind": "region", "name": "C13 / Large castle", "x": 570, "y": 555, "params": {"width": 650, "height": 570}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-13-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 650, "height": 570}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-14", "kind": "region", "name": "C14 / Medium castle", "x": 1460, "y": 791, "params": {"width": 300, "height": 300}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-14-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 300, "height": 300}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-15", "kind": "region", "name": "C15 / Medium castle", "x": 1950, "y": 620, "params": {"width": 500, "height": 460}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-15-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 500, "height": 460}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-5", "kind": "region", "name": "07 / High Citadel", "x": 10500, "y": 0, "params": {"width": 1500, "height": 1450}, "intent": "The largest castle dominates the far right, matching the sketch. Multiple tower levels and a grand gate.", "children": [{"id": "castle-16", "kind": "region", "name": "C16 / Grand citadel", "x": 500, "y": 133, "params": {"width": 820, "height": 900}, "intent": "Grand citadel. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Grand citadel", "city_recipe": "castle", "children": [{"id": "castle-16-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 820, "height": 900}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "daylight", "kind": "object", "definition": "Time", "position": [24, 24], "anchor": "origin", "setup": [{"method": "SetTime", "args": [720]}, {"method": "SetCycleSpeed", "args": [0]}]}]}, {});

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
