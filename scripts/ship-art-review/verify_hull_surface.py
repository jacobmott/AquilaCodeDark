"""Reopen the files and check the new joints, underside, original drawing marks and retained fittings."""
from pathlib import Path
import json
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import verify_dorsal_instruments as dorsal
from hull_surface_contacts import arch, split_mesh
from hull_surface_files import CURRENT, OUT, model
from hull_surface_refit import ARCH, DELTA_HULL, RIB


def delta_seats():
    result={}
    body=arch.tree(DELTA_HULL)
    for side in ("Port","Starboard"):
        ob=arch.obj(side+" ventral armor · swept outer belt")
        pieces=split_mesh(ob)
        assert len(pieces)==14
        walls=0; grounded=0
        for p in pieces:
            grounded+=bool(body.overlap(p.tree))
            for x,y,z in np.unique(p.p.round(4),axis=0):
                hit,n,*_=body.ray_cast((x,y,-300),(0,0,1))
                if hit is None or n.z>-.64: walls+=1
        assert walls==0 and grounded==14,(side,walls,grounded)
        result[side]=dict(plates=14,rooted=grounded,side_wall_vertices=walls)
    saddles=split_mesh(arch.obj("Port courtyard rib · three deck saddles"))
    seats=[bool(p.tree.overlap(arch.tree(RIB))) and bool(p.tree.overlap(arch.tree("Recessed deck between branches"))) for p in saddles]
    assert seats==[True]*3,seats
    aerial=arch.tree("Observatory roof · aerials and vents")
    collars=split_mesh(arch.obj("Observatory aerials · three root collars"))
    assert len(collars)==3 and all(p.tree.overlap(aerial) for p in collars)
    return dict(belts=result,saddles=len(saddles),aerial_collars=len(collars))


def glacier_seats(layout):
    arch_parts=split_mesh(arch.obj(ARCH))
    centers=[(p.lo+p.hi)*.5 for p in arch_parts]
    inner=arch.tree("Survey arch · continuous inner frame")
    selected=[]
    for center in layout["arch"]["centers_m"]:
        distances=np.linalg.norm(centers-np.array(center),axis=1)
        i=int(np.argmin(distances))
        assert distances[i]<.005 and i not in selected
        assert inner.overlap(arch_parts[i].tree),("Arch frame missed armor",center)
        selected.append(i)
    feet=[p for p in arch_parts if p.hi[0]-p.lo[0]>30]
    assert len(feet)==2 and all(inner.overlap(f.tree) for f in feet)
    return dict(armor_blocks=len(selected),sockets=len(feet))


def verify(ship):
    stage=CURRENT[ship]
    directory=OUT/ship/stage
    layout=arch.read(model(ship,stage).parent/"layout.json")
    old_layout=arch.read(dorsal.study.OUT/ship/"layout.json")
    parent_checks=arch.read(dorsal.study.OUT/ship/"reopened.json")["formats"]
    stern=dorsal.stern
    old_stern=arch.read(arch.ROOT/dorsal.study.BASE[ship]["checks"]["path"])["formats"]
    formats={}
    for kind in ("native","exchange"):
        arch.load(model(ship,stage,kind))
        geometry=delta_seats() if ship=="delta-tree" else glacier_seats(layout)
        instruments=dorsal.measure(ship)
        assert instruments==parent_checks[kind]["after"]
        assert dorsal.contacts(ship,old_layout)==parent_checks[kind]["contacts"]
        bank=stern.bank(ship)
        controls=stern.delta_controls(bank) if ship=="delta-tree" else stern.glacier_controls(bank,stern.surfaces(ship))
        canonical=json.loads(json.dumps(controls))
        assert bank==old_stern[kind]["after"]
        assert canonical==old_stern[kind]["controls"],[k for k,v in canonical.items() if v!=old_stern[kind]["controls"].get(k)]
        audit=arch.read(directory/(kind+"-contacts.json"))
        targeted=("Port courtyard rib 7","Observatory roof · aerials and vents","Passenger decks · ") if ship=="delta-tree" else (ARCH,)
        groups=[g for g in audit["groups"] if any(any(n.startswith(prefix) for prefix in targeted) for n in g["parts"])]
        # The physical source may contain separate light/applique layers. Check the specific repaired hardware independently.
        if ship=="delta-tree":
            assert all(not any(n in targeted[:2] for n in g["parts"]) for g in groups)
            assert not groups,groups[:2]
        else:
            assert not groups
        formats[kind]=dict(joints=geometry,retained_instrument_fit=instruments,retained_controls=canonical,
                           outlet_error_px=bank["held_mean_px"],separate_target_groups=len(groups),
                           largest_separate_target_span_m=max([g["span_m"] for g in groups]+[0]))
    assert formats["native"]["joints"]==formats["exchange"]["joints"]
    arch.write(directory/"reopened.json",dict(formats=formats,package=stern.saved.exchange_package(model(ship,stage,"exchange"))))
    print("Checked native and exchange surfaces,",ship,formats["native"]["joints"],flush=True)


if __name__=="__main__":
    verify(sys.argv[-1])
