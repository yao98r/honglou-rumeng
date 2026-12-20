"""Resolve authorial itineraries to current global indices. Run from the workspace."""
import json,re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
DATA=ROOT/'Content/Honglou/Data'

def compile_routes(interface,garden):
    source=re.search(r'(?s)const ITINERARIES=(.*?)(?=\nfunc setup)',interface)
    if not source:raise ValueError('Cannot find itinerary source list')
    routes=json.loads(source[1])
    marks=garden['places']
    locations=marks+garden['rooms']
    indices={}
    for i,o in enumerate(marks):
        for key in [o['name']]+o.get('alias',[]):indices[key]=i
    for i,r in enumerate(garden['rooms'],len(marks)):
        indices.setdefault(r['name'],i)
    # The itinerary's old unindexed name denotes the hall between the
    # provincial-visit archway and Grand View Tower, not another palace.
    corrections={'大觀園正殿':'省親正殿'}
    out=[]
    for name,description,chain in routes:
        original=chain.split('|')
        ids=[indices[corrections.get(n,n)]for n in original]
        stops=[locations[i]['name']for i in ids]
        assert len(set(ids))==len(ids) and 2<=len(ids)<=10
        out.append(dict(name=name,description=description,indices=ids,stops=stops,source_stops=original))
    assert len(out)==9 and sum(len(t['indices'])for t in out)==64
    assert out[4]['stops'][1:3]==['省親正殿','大觀樓上']
    assert locations[out[4]['indices'][2]]['level']==1
    return dict(format=1,places=len(marks),rooms=len(garden['rooms']),routes=out)

if __name__=='__main__':
    interface=(ROOT.parent/'RedChamber/engine/Interface.gd').read_text(encoding='utf-8-sig')
    garden=json.loads((DATA/'garden.json').read_bytes())
    out=compile_routes(interface,garden)
    target=DATA/'tours.json'
    target.write_text(json.dumps(out,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(target)
    for t in out['routes']:print(t['name'],' → '.join(t['stops']),t['indices'])

