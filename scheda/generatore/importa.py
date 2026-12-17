import pcbnew,sys,numpy as np,collections,cv2
b=pcbnew.LoadBoard('grezza.kicad_pcb');mm=pcbnew.FromMM
W,H=580,622;A=W*H
P4={'VBUS','VSYS','BAT+'};P3={'+3V3','GND','LED_K','BZ_K','Q4_D'}
LY=[pcbnew.F_Cu,pcbnew.B_Cu]
nets=collections.defaultdict(list)
for r in open(sys.argv[1]):
    n,a,c=map(int,r.split());nets[n].append((a,c))
pt=lambda q:pcbnew.VECTOR2I(mm(40+(q%A%W)/10),mm(40+(q%A//W)/10))
for n,ss in nets.items():
    nm=b.FindNet(n).GetNetname();w=.4 if nm in P4 else .2 if nm in P3 else .15
    vias={a%A for a,c in ss if a%A==c%A}
    for v in vias:
        x=pcbnew.PCB_VIA(b);x.SetPosition(pt(v));x.SetWidth(mm(.5));x.SetDrill(mm(.3));x.SetNetCode(n);b.Add(x)
    E={tuple(sorted(s)) for s in ss if s[0]%A!=s[1]%A};ad=collections.defaultdict(list)
    for a,c in E: ad[a].append(c);ad[c].append(a)
    used=set()
    for a,c in E:       # fonde i tratti allineati
        if (a,c) in used: continue
        d=c-a;used.add((a,c));lo,hi=a,c
        while tuple((hi,hi+d)) in E and len(ad[hi])==2: used.add((hi,hi+d));hi+=d
        while tuple((lo-d,lo)) in E and len(ad[lo])==2: used.add((lo-d,lo));lo-=d
        t=pcbnew.PCB_TRACK(b);t.SetStart(pt(lo));t.SetEnd(pt(hi));t.SetWidth(mm(w));t.SetLayer(LY[a//A]);t.SetNetCode(n);b.Add(t)
# allarga alimentazioni dove c'e' spazio
ob=[]
for p in b.GetPads(): ob.append(p)
for t in b.GetTracks(): ob.append(t)
def free(t,w):
    s=pcbnew.SHAPE_SEGMENT(t.GetStart(),t.GetEnd(),mm(w))
    bb=t.GetBoundingBox();bb.Inflate(mm(.8))
    for o in ob:
        if o.GetNetCode()==t.GetNetCode() and o.GetNetCode()>0 or not bb.Intersects(o.GetBoundingBox()): continue
        np_=o.Type()==pcbnew.PCB_PAD_T and o.GetAttribute()==pcbnew.PAD_ATTRIB_NPTH
        if not np_ and not o.IsOnLayer(t.GetLayer()): continue
        if o.GetEffectiveShape(t.GetLayer()).Collide(s,mm(.26 if np_ else .16)): return False
    # collo dei ponticelli, bordo
    for f in b.GetFootprints():
        for g in f.GraphicalItems():
            if g.GetLayer()==pcbnew.B_Cu and t.GetLayer()==pcbnew.B_Cu and g.GetEffectiveShape().Collide(s,mm(.16)): return False
    for g in b.GetDrawings():
        if g.GetLayer()==pcbnew.Edge_Cuts and g.GetEffectiveShape().Collide(s,mm(.32)): return False
    for p in(t.GetStart(),t.GetEnd()):
        if p.x>mm(40+51.6-w/2-.02) and mm(53.4-w/2)<p.y<mm(72.4+w/2): return False
    return True
k=0
for t in list(b.GetTracks()):
    if t.Type()!=pcbnew.PCB_TRACE_T or t.GetNetname() not in P4|P3: continue
    for w in(.8,.6,.5,.4,.3):
        if mm(w)<=t.GetWidth(): break
        if free(t,w): t.SetWidth(mm(w));k+=1;break
S=2/30;E=[(76,0),(800,0),(868,68),(868,876),(813,931),(32,931),(0,899),(0,76)]
for l in LY:
    z=pcbnew.ZONE(b);z.SetLayer(l);z.SetNetCode(b.FindNet('GND').GetNetCode());o=z.Outline();o.NewOutline()
    for x,y in E:
        o.Append(pcbnew.VECTOR2I(mm(40+29+(x*S-29)*.987),mm(40+31+(y*S-31)*.987)))
    z.SetLocalClearance(mm(.2));z.SetMinThickness(mm(.2));z.SetThermalReliefGap(mm(.25));z.SetThermalReliefSpokeWidth(mm(.3));z.SetIslandRemovalMode(0);b.Add(z)
for y0,y1 in((6.4,9.3),(53.3,56.1)):
    z=pcbnew.ZONE(b);z.SetIsRuleArea(True);z.SetDoNotAllowCopperPour(True);z.SetDoNotAllowTracks(False);z.SetDoNotAllowVias(False);z.SetDoNotAllowPads(False);z.SetDoNotAllowFootprints(False)
    z.SetLayer(pcbnew.F_Cu);o=z.Outline();o.NewOutline()
    for x,y in((4.6,y0),(55.2,y0),(55.2,y1),(4.6,y1)): o.Append(pcbnew.VECTOR2I(mm(40+x),mm(40+y)))
    b.Add(z)
b.GetDesignSettings().SetAuxOrigin(pcbnew.VECTOR2I(mm(40),mm(40)+mm(62.0667)))
# sigle spostate dove restano leggibili a scheda montata
for r,x,y in(('D5',24.1,33.2),('D1',24.6,22.7),('U6',53.3,36.4),('C5',29.4,26.5)):
    t=b.FindFootprintByReference(r).Reference();t.SetPosition(pcbnew.VECTOR2I(mm(40+x),mm(40+y)))
pcbnew.ZONE_FILLER(b).Fill(b.Zones());b.BuildConnectivity()
pcbnew.SaveBoard('TigerClock.kicad_pcb',b)
print('allargate',k,'non connessi',b.GetConnectivity().GetUnconnectedCount(False) if 0 else '')
pcbnew.WriteDRCReport(b,'drc.txt',pcbnew.EDA_UNITS_MILLIMETRES,True)
