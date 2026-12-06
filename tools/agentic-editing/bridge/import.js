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
