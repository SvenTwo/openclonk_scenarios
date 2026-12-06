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

/* Append: return await ocImportWorld(WORLD, {rootId: OPTIONAL_EXISTING_ROOT_ID});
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

return await ocImportWorld({"version": 1, "id": "city-life", "title": "City Life — Castle Coast", "width": 12000, "height": 2400, "map_zoom": 4, "spawn": [1850, 1050], "definition_groups": ["Objects.ocd"], "validation": {"survival_frames": 45}, "nodes": [{"id": "ground", "kind": "region", "name": "Coastal city plateau", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "profile": [[0, 1900], [600, 1880], [1200, 1770], [1800, 1410], [2200, 1310], [4200, 1270], [6200, 1210], [8200, 1140], [10000, 1080], [12000, 1020]], "water_level": 1650}, "intent": "Sea on the left, a steep coastal rise, then a long gently ascending city terrace. Mixed earth, rock, granite and mineral deposits underneath. Preserve a continuous ground route.", "city_recipe": "coast"}, {"id": "sea", "kind": "region", "name": "01 / Sea & coastal approach", "x": 0, "y": 1450, "params": {"width": 1500, "height": 650}, "intent": "Open sea and a sandy approach at the foot of the cliffs. Starting boundary from the sketch."}, {"id": "mines", "kind": "region", "name": "02 / Coastal mines & undercity", "x": 0, "y": 0, "params": {"width": 12000, "height": 2400, "paths": [[[1570, 1500], [1850, 1650], [2500, 1910], [3500, 2020]], [[3500, 2020], [4800, 2050], [6400, 2100]], [[3500, 2020], [3100, 1780], [2800, 1650]], [[6400, 2100], [8200, 2030], [10000, 2090]], [[10000, 2090], [10800, 1910], [11400, 1830]]], "rooms": [[2500, 2040, 540, 260], [4800, 2210, 650, 300], [8000, 2200, 680, 330], [11100, 2050, 700, 300]]}, "intent": "A coastal mine mouth beneath the city connects to ore chambers and a long undercity route. Later links to castle cellars. Mining machinery and transport objects: TO DEFINE.", "city_recipe": "mine"}, {"id": "skyline", "kind": "region", "name": "Backdrop / Skyscraper skyline", "x": 1800, "y": 180, "params": {"width": 10000, "height": 1150}, "intent": "Distant modern skyscrapers behind the medieval castle foreground. Non-colliding parallax scenery. Custom skyline assets and rendering: TO DEFINE.", "export": false}, {"id": "district-1", "kind": "region", "name": "03 / Harbour Ward", "x": 1750, "y": 0, "params": {"width": 1550, "height": 1450}, "intent": "Small defensive castles overlook the sea and mine approach.", "children": [{"id": "castle-01", "kind": "region", "name": "C01 / Small castle", "x": 350, "y": 1120, "params": {"width": 200, "height": 190}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-01-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 200, "height": 190}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-02", "kind": "region", "name": "C02 / Small castle", "x": 790, "y": 1074, "params": {"width": 280, "height": 230}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-02-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 280, "height": 230}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-03", "kind": "region", "name": "C03 / Medium castle", "x": 1190, "y": 973, "params": {"width": 310, "height": 320}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-03-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 310, "height": 320}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-2", "kind": "region", "name": "04 / Old Quarter", "x": 3300, "y": 0, "params": {"width": 2200, "height": 1450}, "intent": "Close-set small and medium castles; streets and courtyards between them.", "children": [{"id": "castle-04", "kind": "region", "name": "C04 / Small castle", "x": 200, "y": 1068, "params": {"width": 220, "height": 210}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-04-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 220, "height": 210}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-05", "kind": "region", "name": "C05 / Large castle", "x": 620, "y": 820, "params": {"width": 520, "height": 450}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-05-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 520, "height": 450}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-06", "kind": "region", "name": "C06 / Small castle", "x": 1360, "y": 1028, "params": {"width": 240, "height": 230}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-06-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 240, "height": 230}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-07", "kind": "region", "name": "C07 / Medium castle", "x": 1750, "y": 898, "params": {"width": 400, "height": 340}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-07-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 400, "height": 340}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-3", "kind": "region", "name": "05 / Crown Ward", "x": 5500, "y": 0, "params": {"width": 2400, "height": 1450}, "intent": "A large stronghold anchors a chain of medium castles and watchtowers.", "children": [{"id": "castle-08", "kind": "region", "name": "C08 / Small castle", "x": 100, "y": 979, "params": {"width": 250, "height": 240}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-08-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 250, "height": 240}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-09", "kind": "region", "name": "C09 / Large castle", "x": 520, "y": 669, "params": {"width": 600, "height": 540}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-09-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 600, "height": 540}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-10", "kind": "region", "name": "C10 / Small castle", "x": 1370, "y": 966, "params": {"width": 240, "height": 220}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-10-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 240, "height": 220}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-11", "kind": "region", "name": "C11 / Medium castle", "x": 1810, "y": 799, "params": {"width": 420, "height": 360}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-11-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 420, "height": 360}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-4", "kind": "region", "name": "06 / East Ramparts", "x": 7900, "y": 0, "params": {"width": 2600, "height": 1450}, "intent": "Repeated fortifications and larger castles rise toward the eastern high ground.", "children": [{"id": "castle-12", "kind": "region", "name": "C12 / Small castle", "x": 130, "y": 880, "params": {"width": 280, "height": 260}, "intent": "Small castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Small castle", "city_recipe": "castle", "children": [{"id": "castle-12-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 280, "height": 260}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-13", "kind": "region", "name": "C13 / Large castle", "x": 570, "y": 555, "params": {"width": 650, "height": 570}, "intent": "Large castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Large castle", "city_recipe": "castle", "children": [{"id": "castle-13-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 650, "height": 570}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-14", "kind": "region", "name": "C14 / Medium castle", "x": 1460, "y": 791, "params": {"width": 300, "height": 300}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-14-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 300, "height": 300}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}, {"id": "castle-15", "kind": "region", "name": "C15 / Medium castle", "x": 1950, "y": 620, "params": {"width": 500, "height": 460}, "intent": "Medium castle. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Medium castle", "city_recipe": "castle", "children": [{"id": "castle-15-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 500, "height": 460}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "district-5", "kind": "region", "name": "07 / High Citadel", "x": 10500, "y": 0, "params": {"width": 1500, "height": 1450}, "intent": "The largest castle dominates the far right, matching the sketch. Multiple tower levels and a grand gate.", "children": [{"id": "castle-16", "kind": "region", "name": "C16 / Grand citadel", "x": 500, "y": 133, "params": {"width": 820, "height": 900}, "intent": "Grand citadel. Masonry blockout with gate, towers, battlements and internal galleries. Final castle objects, doors and furnishings: TO DEFINE.", "castle_size": "Grand citadel", "city_recipe": "castle", "children": [{"id": "castle-16-future", "kind": "region", "name": "Future assets & rooftop enemies", "x": 0, "y": 0, "params": {"width": 820, "height": 900}, "intent": "Enemy silhouettes on the battlements follow the sketch. Enemy type, allegiance, equipment, AI and custom castle modules will be described later.", "export": false}]}]}, {"id": "daylight", "kind": "object", "definition": "Time", "position": [24, 24], "anchor": "origin", "setup": [{"method": "SetTime", "args": [720]}, {"method": "SetCycleSpeed", "args": [0]}]}]}, {});
