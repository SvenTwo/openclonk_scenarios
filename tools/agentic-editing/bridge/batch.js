/* Sequential idempotent staging batches. Load export.js before this source.
 * Each script carries one payload and discovers its draft via operationId.
 * Drafts are not scenario roots; only finalization publishes a complete root.
 */
async function ocMaterializeBatch(payload) {
  if(figma.editorType!=='figma') throw new Error('World hierarchy needs Figma Design');
  const read=(node,key)=>{const v=node.getSharedPluginData('openclonk',key);return v?JSON.parse(v):null;};
  const write=(node,key,value)=>node.setSharedPluginData('openclonk',key,JSON.stringify(value));
  const walk=node=>[node,...('children' in node?node.children.flatMap(walk):[])];
  function own(node) {const value=ocExportWorld(node).root;delete value.children;return JSON.stringify(value);}
  async function checkPrevious() {
    if(!payload.previousRootId) return null;
    const previous=await figma.getNodeByIdAsync(payload.previousRootId);
    if(!previous) throw new Error('Previous scenario root disappeared');
    let expected=payload.expectedSnapshot;
    if(!expected && root) {
      const state=read(root,'batch');
      if(state.expectedChunks) {
        const parts=[];
        for(let i=0;i<state.expectedChunks;i++) {
          const part=read(root,'batchExpected'+i);
          if(typeof part!=='string') throw new Error('Expected snapshot is missing chunks');
          parts.push(part);
        }
        expected=parts.join('');
      }
    }
    if(!expected || JSON.stringify(ocExportWorld(previous))!==JSON.stringify(JSON.parse(expected)))
      throw new Error('Design changed since snapshot; reconcile before finalizing');
    return previous;
  }
  const matching=figma.currentPage.children.filter(n=>read(n,'batch')?.operationId===payload.operationId);
  if(matching.length>1) throw new Error('Duplicate draft operation IDs');
  let root=matching[0];
  if(root && read(root,'batch').status==='complete') {
    const nodes=walk(root);return {rootId:root.id,operationId:payload.operationId,status:'complete',replayed:true,
      createdNodeIds:[],affectedNodeIds:nodes.map(n=>n.id),entityNodes:Object.fromEntries(nodes.map(n=>[read(n,'entity')?.id,n.id]).filter(([id])=>id))};
  }
  if(payload.stage==='init') {
    if(root) return {rootId:root.id,operationId:payload.operationId,status:'draft',replayed:true,createdNodeIds:[],affectedNodeIds:[root.id]};
    const previous=payload.expectedChunks?await figma.getNodeByIdAsync(payload.previousRootId):await checkPrevious();
    if(payload.previousRootId&&!previous)throw new Error('Previous scenario root disappeared');
    root=figma.createFrame();
    try {
      write(root,'batch',{operationId:payload.operationId,status:'draft',expectedCount:payload.entityCount,
        expectedBatches:payload.batchCount,previousRootId:payload.previousRootId||null,
        expectedChunks:payload.expectedChunks||0,snapshotReceipts:{},receipts:{}});
      const meta={...payload.world,kind:'draft'};delete meta.nodes;
      write(root,'entity',meta);
      root.name=(payload.world.title||payload.world.id)+' [detailing draft]';
      root.resize(payload.world.width,payload.world.height);root.clipsContent=false;
      root.x=previous?previous.x:160;root.y=previous?previous.y:160;
      root.fills=[{type:'SOLID',color:{r:.70,g:.84,b:.94}}];root.visible=false;
      return {rootId:root.id,operationId:payload.operationId,status:'draft',createdNodeIds:[root.id],affectedNodeIds:[root.id]};
    } catch(error) {root.remove();throw error;}
  }
  if(!root) throw new Error('Draft missing; run the init batch first on the same page');
  const state=read(root,'batch');
  if(payload.stage==='baseline') {
    if(payload.index<0||payload.index>=state.expectedChunks) throw new Error('Invalid snapshot chunk index');
    if(payload.index>0&&!state.snapshotReceipts[String(payload.index-1)]) throw new Error('Run snapshot chunks in sequence');
    const previous=read(root,'batchExpected'+payload.index);
    if(previous!==null&&previous!==payload.chunk)throw new Error('Snapshot chunk retry differs');
    write(root,'batchExpected'+payload.index,payload.chunk);
    state.snapshotReceipts[String(payload.index)]=true;write(root,'batch',state);
    return {rootId:root.id,operationId:payload.operationId,status:'draft',snapshotChunk:payload.index,
      createdNodeIds:[],affectedNodeIds:[root.id]};
  }
  if(Object.keys(state.snapshotReceipts||{}).length!==(state.expectedChunks||0)) throw new Error('Expected snapshot chunks are incomplete');
  const entities=new Map();const intentNodes=new Map();
  for(const n of walk(root)) {
    const marker=read(n,'batchEntity');
    if(marker) {
      if(marker.operationId!==payload.operationId) throw new Error('Foreign entity in draft');
      if(entities.has(marker.id)) throw new Error('Duplicate entity ID in draft: '+marker.id);
      entities.set(marker.id,n);
    }
    const label=read(n,'batchIntent');if(label) intentNodes.set(label.target,n);
  }
  await figma.loadFontAsync({family:'Inter',style:'Regular'});
  const world=read(root,'entity');
  const palette={"Rock-rock":[0.38,0.4,0.43],"Rock-rock_smooth":[0.25,0.29,0.32],"Granite-granite":[0.55,0.56,0.55],"Earth-earth":[0.47,0.31,0.18],"Earth-earth_root":[0.38,0.25,0.15],"Earth-earth_spongy":[0.56,0.39,0.24],"Sand-sand":[0.86,0.74,0.44],"SandDry-sand":[0.92,0.83,0.59],"Coal-coal":[0.16,0.18,0.15],"Firestone-firestone":[0.76,0.27,0.12],"Gold-gold":[0.96,0.73,0.16],"Ore-ore":[0.54,0.33,0.26],"Lava-lava_red":[1,0.35,0.03],"DuroLava-lava_red":[1,0.25,0.02],"Water-water":[0.2,0.51,0.79],"Tunnel-tunnel":[0.15,0.16,0.19],"Brick-brick":[0.57,0.5,0.4]};
  const createdNodeIds=[];const affectedNodeIds=[root.id];const resultEntities={};
  function verify(node,marker) {
    if(own(node)!==marker.own) throw new Error('Draft entity changed during materialization: '+marker.id);
    const parent=marker.parentId?entities.get(marker.parentId):root;
    if(node.parent?.id!==parent?.id) throw new Error('Draft entity was reparented: '+marker.id);
    const label=intentNodes.get(marker.id);
    if(marker.intentId && (!label || label.id!==marker.intentId || own(label)!==marker.intentOwn))
      throw new Error('Draft intent label changed: '+marker.id);
  }
  function create(record,parent) {
    const e=record.entity;const meta={...e};delete meta.children;
    let node, label;let offset=[0,0];
    try {
      if(e.kind==='terrain') {
        if(!Array.isArray(e.polygon)||e.polygon.length<3) throw new Error('Terrain needs polygon: '+e.id);
        offset=[Math.min(...e.polygon.map(p=>p[0])),Math.min(...e.polygon.map(p=>p[1]))];
        meta._polygon_offset=offset;node=figma.createVector();
        node.vectorPaths=[{windingRule:'NONZERO',data:e.polygon.map((p,i)=>(i?'L ':'M ')+(p[0]-offset[0])+' '+(p[1]-offset[1])).join(' ')+' Z'}];
        const c=e.operation==='clear'?[.15,.16,.19]:(palette[e.material]||[.5,.4,.5]);
        node.fills=[{type:'SOLID',color:{r:c[0],g:c[1],b:c[2]}}];
        node.strokes=[];if(e.channel==='bg') node.visible=false;
      } else if(e.kind==='object'||e.kind==='anchor') {
        node=figma.createEllipse();node.resize(12,12);meta.marker_offset=[6,6];
        node.fills=[{type:'SOLID',color:{r:e.kind==='object'?.22:.95,g:.65,b:.23}}];
      } else if(e.kind==='annotation') {
        node=figma.createText();node.fontName={family:'Inter',style:'Regular'};
        node.characters=e.text||'';node.fontSize=16;
      } else {
        node=figma.createFrame();node.clipsContent=false;
        node.resize(Math.max(1,e.width||e.params?.width||world.width),Math.max(1,e.height||e.params?.height||world.height));node.fills=[];
      }
      parent.appendChild(node);node.name=e.name||e.definition||e.id;
      const p=e.position||[0,0],object=e.kind==='object'||e.kind==='anchor';
      node.x=(e.x||0)+offset[0]+(object?p[0]-6:0);node.y=(e.y||0)+offset[1]+(object?p[1]-6:0);
      if(e.kind==='region') meta._frame_size=[node.width,node.height];
      write(node,'entity',meta);
      if(e.kind==='region'&&e.intent) {
        label=figma.createText();label.fontName={family:'Inter',style:'Regular'};
        label.characters=e.intent;label.fontSize=14;node.appendChild(label);
        label.x=0;label.y=-24;label.name='Intent — '+e.id;
        write(label,'entity',{kind:'intent',target:e.id});write(label,'batchIntent',{target:e.id,operationId:payload.operationId});
      }
      write(node,'batchEntity',{operationId:payload.operationId,id:e.id,parentId:record.parentId,
        key:record.key,own:own(node),intentId:label?.id||null,intentOwn:label?own(label):null});
      createdNodeIds.push(node.id);if(label) {createdNodeIds.push(label.id);intentNodes.set(e.id,label);}
      return node;
    } catch(error) {if(label)label.remove();if(node)node.remove();throw error;}
  }
  if(payload.stage==='append') {
    if(payload.index<0||payload.index>=state.expectedBatches) throw new Error('Invalid batch index');
    if(payload.index>0&&!state.receipts[String(payload.index-1)]) throw new Error('Run append batches in sequence');
    for(const record of payload.records) {
      let node=entities.get(record.entity.id);
      if(node) {
        const marker=read(node,'batchEntity');
        if(marker.key!==record.key||marker.parentId!==record.parentId) throw new Error('Retry data differs for '+record.entity.id);
        verify(node,marker);
      } else {
        const parent=record.parentId?entities.get(record.parentId):root;
        if(!parent||!('appendChild' in parent)) throw new Error('Missing/non-container parent '+record.parentId);
        node=create(record,parent);entities.set(record.entity.id,node);
      }
      affectedNodeIds.push(node.id);resultEntities[record.entity.id]=node.id;
      const label=intentNodes.get(record.entity.id);if(label)affectedNodeIds.push(label.id);
    }
    state.receipts[String(payload.index)]=payload.records.map(r=>r.entity.id);write(root,'batch',state);
    return {rootId:root.id,operationId:payload.operationId,status:'draft',batchIndex:payload.index,
      createdNodeIds,affectedNodeIds,entityNodes:resultEntities,completedBatches:Object.keys(state.receipts).length};
  }
  if(payload.stage!=='finalize') throw new Error('Unknown batch stage');
  const previous=await checkPrevious();
  if(Object.keys(state.receipts).length!==state.expectedBatches) throw new Error('Draft is missing batches');
  const ids=Object.values(state.receipts).flat();
  if(ids.length!==state.expectedCount||new Set(ids).size!==state.expectedCount||entities.size!==state.expectedCount)
    throw new Error('Draft entity inventory does not match expected count');
  for(const id of ids) {const node=entities.get(id);if(!node)throw new Error('Missing entity '+id);verify(node,read(node,'batchEntity'));}
  for(const node of walk(root)) {
    if(node!==root&&!read(node,'batchEntity')&&!read(node,'batchIntent')) throw new Error('Unexpected untracked node in draft');
  }
  // Keep human intent labels above child geometry after BFS construction.
  for(const [id,label] of intentNodes) entities.get(id).appendChild(label);
  world.kind='scenario';write(root,'entity',world);root.name=world.title||world.id;
  root.visible=true;
  if(previous) {previous.visible=false;previous.name+=' [previous revision]';}
  state.status='complete';write(root,'batch',state);
  figma.viewport.scrollAndZoomIntoView([root]);
  return {rootId:root.id,operationId:payload.operationId,status:'complete',createdNodeIds:[],
    affectedNodeIds:[...walk(root).map(n=>n.id),...(previous?[previous.id]:[])],entityNodes:Object.fromEntries([...entities].map(([id,n])=>[id,n.id])),
    intentNodes:Object.fromEntries([...intentNodes].map(([id,n])=>[id,n.id])),previousRootId:previous?.id||null,
    previewLimitations:['Ownership groups can prevent global terrain draw-order interleaving; compiled preview is authoritative.']};
}
