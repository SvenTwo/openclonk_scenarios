"""Honest catalogue coverage, counting exported definition types rather than instances."""
from collections import Counter, defaultdict
from .ecology import load_catalogue


def catalogue_coverage(world):
    catalogue=load_catalogue()
    exported=Counter(); suppressed=defaultdict(list)
    def visit(nodes,enabled=True):
        for node in nodes:
            active=enabled and node.get('export',True)
            if node.get('kind')=='object':
                if active:exported[node['definition']]+=1
                else:suppressed[node['definition']].append(node.get('_placement',{}).get('warning','Explicitly disabled'))
            visit(node.get('children',[]),active)
    visit(world.get('nodes',[]))
    rows=[];categories={}
    for entry in catalogue['objects']:
        ident=entry['id'];category=entry['category']
        row={'id':ident,'category':category,'habitats':entry.get('habitats',[]),
             'instances':exported[ident],'auto_select':entry.get('auto_select',False),
             'status':'exported' if exported[ident] else ('placement failed' if ident in suppressed else 'not selected'),
             'warnings':sorted(set(suppressed.get(ident,[]))), 'source':entry['source']}
        rows.append(row)
        summary=categories.setdefault(category,{'catalogued':0,'exported_types':0})
        summary['catalogued']+=1;summary['exported_types']+=bool(exported[ident])
    return {'world':world['id'],'catalogued_types':len(rows),'exported_types':sum(r['instances']>0 for r in rows),
            'exported_instances':sum(exported.values()),'categories':categories,'objects':rows,
            'note':'Export coverage is not runtime survival evidence. Use the smoke result and OCWORLD_SURVIVAL_VERIFIED separately.'}


def coverage_markdown(report):
    lines=['# Living Atlas object coverage','',f"{report['exported_types']} / {report['catalogued_types']} catalogue types exported in {report['exported_instances']} instances.",'',report['note'],'',
           '| Category | Exported types | Catalogued types |','| --- | ---: | ---: |']
    for category,counts in sorted(report['categories'].items()):
        lines.append(f"| {category} | {counts['exported_types']} | {counts['catalogued']} |")
    lines+=['','| Object | Category | Suitable places | Instances | Status |','| --- | --- | --- | ---: | --- |']
    for row in report['objects']:
        lines.append(f"| {row['id']} | {row['category']} | {', '.join(row['habitats'])} | {row['instances']} | {row['status']} |")
    lines+=['','## Placement warnings','']
    for row in report['objects']:
        if row['warnings']:lines.append(f"- **{row['id']}**: {'; '.join(row['warnings'])}")
    return '\n'.join(lines)+'\n'
