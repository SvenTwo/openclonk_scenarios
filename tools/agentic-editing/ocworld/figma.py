"""Figma snapshot adapter. Geometry comes from live nodes, semantics from shared data.

Only translation transforms and closed straight-line paths are accepted in v1.
The adapter intentionally rejects unsupported geometry instead of approximating it.
"""
from __future__ import annotations

import copy
import json
import math
import os
import re
import urllib.error
import urllib.parse
import urllib.request


class FigmaError(ValueError):
    pass


def fetch_snapshot(file_key: str, node_id: str | None = None, token: str | None = None) -> dict:
    """Fetch REST geometry + shared metadata without recording credentials."""
    token = token or os.environ.get("FIGMA_ACCESS_TOKEN")
    if not token:
        raise FigmaError("Set FIGMA_ACCESS_TOKEN or supply a saved bridge snapshot")
    if not re.fullmatch(r"[A-Za-z0-9_-]+", file_key):
        raise FigmaError("Expected a Figma file key, not a URL")
    query = {"geometry": "paths", "plugin_data": "shared"}
    path = f"https://api.figma.com/v1/files/{file_key}"
    if node_id:
        path += "/nodes"
        query["ids"] = node_id
    req = urllib.request.Request(path + "?" + urllib.parse.urlencode(query), headers={"X-Figma-Token": token})
    try:
        with urllib.request.urlopen(req, timeout=60) as response:
            return json.load(response)
    except urllib.error.HTTPError as exc:
        raise FigmaError(f"Figma REST request failed: HTTP {exc.code}") from None
    except (urllib.error.URLError, TimeoutError):
        raise FigmaError("Figma REST request failed: network unavailable or timed out") from None


def _metadata(node):
    data = node.get("sharedPluginData", {}).get("openclonk", {}).get("entity")
    if data is None:
        data = node.get("entity")
    if not data:
        return None
    try:
        result = json.loads(data) if isinstance(data, str) else copy.deepcopy(data)
    except (ValueError, TypeError):
        raise FigmaError(f"Invalid entity metadata on node {node.get('id')}") from None
    if not isinstance(result, dict):
        raise FigmaError("Entity metadata must be an object")
    return result


def _translation(node):
    t = node.get("relativeTransform")
    if t is None:
        # Bridge always emits transforms; REST geometry=paths should too.
        if "x" in node and "y" in node:
            return float(node["x"]), float(node["y"])
        raise FigmaError(f"Node {node.get('id')} has no relative transform; fetch geometry=paths")
    if len(t) != 2 or any(len(row) != 3 for row in t):
        raise FigmaError("Malformed relative transform")
    if not all(math.isfinite(float(x)) for row in t for x in row):
        raise FigmaError("Non-finite transform")
    if any(abs(a-b) > 1e-7 for a,b in zip((t[0][0],t[0][1],t[1][0],t[1][1]), (1,0,0,1))):
        raise FigmaError(f"Rotation, skew, or scale is unsupported on {node.get('id')}; flatten it first")
    return float(t[0][2]), float(t[1][2])


def _size(node):
    size = node.get("size", {})
    w,h = node.get("width", size.get("x")), node.get("height", size.get("y"))
    if w is None or h is None:
        raise FigmaError(f"Missing local size on node {node.get('id')}")
    return float(w),float(h)


def parse_polygon(path: str) -> list:
    """Parse a single closed SVG M/L/H/V path, including relative variants."""
    tokens = re.findall(r"[A-Za-z]|[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][-+]?\d+)?", path)
    residue = re.sub(r"[A-Za-z]|[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][-+]?\d+)?|[\s,]", "", path)
    if residue:
        raise FigmaError("Invalid path characters")
    points=[]; i=0; cmd=None; x=y=0.; closed=False
    while i < len(tokens):
        if tokens[i].isalpha():
            cmd=tokens[i];i+=1
            if cmd.upper() not in ("M","L","H","V","Z"):
                raise FigmaError("Only straight closed paths are supported; flatten curves first")
            if cmd.upper()=="Z":
                closed=True
                if i != len(tokens):
                    raise FigmaError("Multiple path contours/holes are not supported in v1")
                break
            if cmd.upper()=="M" and points:
                raise FigmaError("Multiple path contours/holes are not supported in v1")
        if cmd is None or (not points and cmd.upper() != "M"):
            raise FigmaError("Path must begin with M")
        n=1 if cmd.upper() in ("H","V") else 2
        try:
            vals=[float(tokens[i+j]) for j in range(n)]
        except (ValueError,IndexError):
            raise FigmaError("Incomplete path coordinate") from None
        i+=n
        if not all(math.isfinite(v) for v in vals):
            raise FigmaError("Non-finite path coordinates")
        relative=cmd.islower()
        if cmd.upper()=="H": x=vals[0]+(x if relative else 0)
        elif cmd.upper()=="V": y=vals[0]+(y if relative else 0)
        else:
            x,y=vals[0]+(x if relative else 0),vals[1]+(y if relative else 0)
        points.append([x,y])
        if cmd.upper()=="M":cmd="l" if relative else "L"
    if not closed or len(points)<3:
        raise FigmaError("Terrain paths must be closed polygons with at least three points")
    if points[0]==points[-1]:points.pop()
    return points


def _snap_to_authored(value, authored, magnitude=0):
    """Recover source precision lost to Figma float32 storage, not round all edits.

    The live value remains authoritative outside a small magnitude-aware error
    envelope. Restoring the exact stored source value avoids hash boundary flips.
    """
    if not isinstance(authored, (int, float)) or isinstance(authored, bool):
        return value
    tolerance = 1e-4 + 1e-6 * max(abs(value), abs(authored), abs(magnitude))
    return authored if abs(value - authored) <= tolerance else value


def normalize_snapshot(snapshot: dict, root_id: str | None = None) -> dict:
    """Normalize plugin export or Figma REST file/nodes response to world IR."""
    if snapshot.get("version")==1 and isinstance(snapshot.get("nodes"),list) and "width" in snapshot:
        return copy.deepcopy(snapshot)
    if "root" in snapshot:
        roots=[snapshot["root"]]
    elif "document" in snapshot:
        roots=[snapshot["document"]]
    elif isinstance(snapshot.get("nodes"),dict):
        roots=[n["document"] for n in snapshot["nodes"].values() if n and n.get("document")]
    else:
        roots=[snapshot]
    def walk(node):
        yield node
        for child in node.get("children",[]):yield from walk(child)
    candidates=[n for r in roots for n in walk(r) if (n.get("id")==root_id if root_id else (_metadata(n) or {}).get("kind")=="scenario")]
    if len(candidates)!=1:
        raise FigmaError("Select exactly one scenario frame (supply root_id if needed)")
    root=candidates[0]; world=_metadata(root)
    if not world or world.get("kind")!="scenario":raise FigmaError("Root must have scenario metadata")
    _translation(root) # Root position is ignored, but unsupported rotation must be caught.
    world.pop("kind",None);world.pop("children",None)
    world.setdefault("version",1);world.setdefault("title",root.get("name","OpenClonk world"))
    width,height=_size(root)
    world["width"]=_snap_to_authored(width,world.get("width"))
    world["height"]=_snap_to_authored(height,world.get("height"))
    seen=set()
    def convert(node, offset=(0,0)):
        meta=_metadata(node);dx,dy=_translation(node);dx+=offset[0];dy+=offset[1]
        if not meta:
            # Explicitly decorative nodes do not contribute geometry. Unmarked groups
            # are traversed so typed descendants remain importable.
            return [e for c in node.get("children",[]) for e in convert(c,(dx,dy))]
        kind=meta.get("kind")
        if kind in ("decoration","intent"):
            return []
        if kind not in ("region","terrain","object","anchor","story","annotation"):
            raise FigmaError(f"Unsupported entity kind {kind!r}")
        entity=copy.deepcopy(meta);entity.pop("children",None)
        eid=entity.get("id")
        if not eid or eid in seen:raise FigmaError(f"Missing or duplicate stable entity ID: {eid}")
        seen.add(eid);entity["name"]=node.get("name",entity.get("name",eid))
        if kind=="terrain":
            if node.get("type")=="RECTANGLE":
                w,h=_size(node);poly=[[0,0],[w,0],[w,h],[0,h]]
            else:
                paths=node.get("vectorPaths",node.get("fillGeometry",[]))
                if len(paths)!=1:raise FigmaError(f"Terrain {eid} needs exactly one vector path")
                poly=parse_polygon(paths[0].get("data",paths[0].get("path","")))
            offset=entity.pop("_polygon_offset",[0,0])
            # Restore authored local origin after Figma's vector bounding-box
            # normalization. Node dragging still changes x/y by the real delta.
            poly=[[p[0]+offset[0],p[1]+offset[1]] for p in poly]
            authored=entity.get("polygon",[])
            if len(authored)==len(poly):
                poly=[[_snap_to_authored(p[axis],old[axis],offset[axis]) for axis in range(2)]
                      for p,old in zip(poly,authored)]
            entity.update(x=_snap_to_authored(dx-offset[0],entity.get("x",0),dx),
                          y=_snap_to_authored(dy-offset[1],entity.get("y",0),dy),polygon=poly)
        elif kind in ("object","anchor"):
            # Marker origin is stored in local icon units, independent of engine anchor.
            marker=entity.pop("marker_offset",[0,0])
            authored=entity.get("position")
            position=[dx+marker[0],dy+marker[1]]
            if authored is not None:
                position=[_snap_to_authored(position[axis],authored[axis]+entity.get(key,0))
                          for axis,key in enumerate(("x","y"))]
            entity.update(x=0,y=0,position=position)
        else:
            entity.update(x=_snap_to_authored(dx,entity.get("x",0)),
                          y=_snap_to_authored(dy,entity.get("y",0)))
            if kind=="region":
                w,h=_size(node)
                old_size=entity.pop("_frame_size",None)
                if old_size is not None:
                    w=_snap_to_authored(w,old_size[0]);h=_snap_to_authored(h,old_size[1])
                if old_size is None or list(old_size)!=[w,h]:
                    entity["width"]=w;entity["height"]=h
                    # Only a real resize changes recipe parameters. Importing an
                    # unmodified generated region must retain its input signature.
                    entity.setdefault("params",{}).update(width=w,height=h)
                for child in node.get("children",[]):
                    child_meta=_metadata(child) or {}
                    if child_meta.get("kind")=="intent" and "characters" in child:
                        entity["intent"]=child["characters"]
            if kind=="annotation" and "characters" in node:entity["text"]=node["characters"]
        children=[e for c in node.get("children",[]) for e in convert(c)]
        if children:entity["children"]=children
        return [entity]
    world["nodes"]=[e for child in root.get("children",[]) for e in convert(child)]
    return world


def snapshot_script(root_id: str) -> str:
    """Return Plugin API JS for the staging tool or a plugin runner."""
    from pathlib import Path
    script = (Path(__file__).resolve().parent.parent / 'bridge/export.js').read_text()
    return script + '\nreturn ocExportWorld(await figma.getNodeByIdAsync(' + json.dumps(root_id) + '));\n'


def materialize_script(world: dict, root_id: str | None = None, expected_snapshot: dict | str | None = None) -> str:
    """Build import JS; replacements require the captured baseline snapshot."""
    from pathlib import Path
    bridge = Path(__file__).resolve().parent.parent / 'bridge'
    if root_id and expected_snapshot is None:
        raise FigmaError('Replacing a design root requires expected_snapshot from its prior export')
    options = {}
    if root_id:
        options['rootId'] = root_id
        options['expectedSnapshot'] = (expected_snapshot if isinstance(expected_snapshot,str)
                                       else json.dumps(expected_snapshot,separators=(',',':'),ensure_ascii=False))
    script = (bridge/'export.js').read_text() + '\n' + (bridge/'import.js').read_text()
    return script + '\nreturn await ocImportWorld(' + json.dumps(world,ensure_ascii=False) + ', ' + json.dumps(options,ensure_ascii=False) + ');\n'


def materialize_scripts(world: dict, root_id: str | None = None,
                        expected_snapshot: dict | str | None = None,
                        max_chars: int = 45000) -> list[str]:
    """Create bounded, sequential, idempotent Plugin API materialization scripts.

    Scripts discover their own hidden draft through a deterministic operation ID.
    Only the final script publishes a scenario and hides the previous revision.
    Oversized baselines are split into metadata chunks; oversized individual entities are rejected.
    """
    from collections import deque
    from hashlib import sha256
    from pathlib import Path
    if not 12000 <= max_chars < 50000:
        raise FigmaError('max_chars must be at least 12000 and below staging limit 50000')
    if root_id and expected_snapshot is None:
        raise FigmaError('Replacing a design root requires expected_snapshot from its prior export')
    if isinstance(expected_snapshot, str):
        expected_snapshot = json.loads(expected_snapshot)
    encode = lambda data: json.dumps(data, ensure_ascii=True, separators=(',', ':'))
    bridge = Path(__file__).resolve().parent.parent / 'bridge'
    source = (bridge/'export.js').read_text() + '\n' + (bridge/'batch.js').read_text()
    def script(payload):
        return source + '\nreturn await ocMaterializeBatch(' + encode(payload) + ');\n'
    operation_id = sha256(encode([world, root_id, expected_snapshot]).encode()).hexdigest()[:32]
    common = {'operationId': operation_id}
    expected = encode(expected_snapshot) if root_id else None
    def earliest(entity):
        if entity.get('kind') == 'terrain':
            return entity.get('order', 0)
        return min((earliest(child) for child in entity.get('children', [])), default=float('inf'))
    def ordered(entities):
        return sorted(entities, key=lambda e: (earliest(e), e['id'] if earliest(e) != float('inf') else ''))
    records = []
    seen = set()
    queue = deque((None, entity) for entity in ordered(world.get('nodes', [])))
    while queue:
        parent_id, original = queue.popleft()
        entity = copy.deepcopy(original)
        children = entity.pop('children', [])
        eid = entity.get('id')
        if not eid or eid in seen:
            raise FigmaError(f'Missing or duplicate stable entity ID: {eid}')
        seen.add(eid)
        key = sha256(encode([parent_id, entity]).encode()).hexdigest()
        records.append({'parentId': parent_id, 'key': key, 'entity': entity})
        queue.extend((eid, child) for child in ordered(children))
    batches = []
    current = []
    for record in records:
        proposed = {**common, 'stage':'append', 'index':len(batches), 'records':current + [record]}
        if len(script(proposed)) > max_chars:
            if not current:
                raise FigmaError(f"Entity {record['entity']['id']} exceeds batch tool limit; split its geometry/metadata")
            batches.append(current)
            current = [record]
            if len(script({**common,'stage':'append','index':len(batches),'records':current})) > max_chars:
                raise FigmaError(f"Entity {record['entity']['id']} exceeds batch tool limit; split its geometry/metadata")
        else:
            current.append(record)
    if current:
        batches.append(current)
    root_meta = copy.deepcopy(world)
    root_meta.pop('nodes', None)
    initial = {**common, 'stage':'init', 'world':root_meta, 'entityCount':len(records),
               'batchCount':len(batches), 'previousRootId':root_id, 'expectedSnapshot':expected}
    final = {**common, 'stage':'finalize', 'previousRootId':root_id, 'expectedSnapshot':expected}
    baseline_scripts = []
    if expected and (len(script(initial)) > max_chars or len(script(final)) > max_chars):
        # Persist an oversized read baseline in several hidden-draft metadata keys.
        # Exact comparison still occurs at finalization; no content is truncated.
        offset = 0
        while offset < len(expected):
            low, high = 1, len(expected) - offset
            best = 0
            while low <= high:
                length = (low + high) // 2
                candidate = script({**common, 'stage':'baseline', 'index':len(baseline_scripts),
                                    'chunk':expected[offset:offset+length]})
                if len(candidate) <= max_chars:
                    best = length
                    low = length + 1
                else:
                    high = length - 1
            if not best:
                raise FigmaError('Script cap is too small for a snapshot chunk')
            baseline_scripts.append(script({**common, 'stage':'baseline', 'index':len(baseline_scripts),
                                            'chunk':expected[offset:offset+best]}))
            offset += best
        initial['expectedSnapshot'] = None
        initial['expectedChunks'] = len(baseline_scripts)
        final['expectedSnapshot'] = None
    result = [script(initial), *baseline_scripts]
    result.extend(script({**common,'stage':'append','index':i,'records':batch}) for i,batch in enumerate(batches))
    result.append(script(final))
    if any(len(code) > max_chars for code in result):
        raise FigmaError('Root metadata exceeds batch limit; reduce the root metadata or select a smaller scenario')
    return result
