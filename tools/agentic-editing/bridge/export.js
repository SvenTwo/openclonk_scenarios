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
