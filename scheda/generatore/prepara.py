import pcbnew,numpy as np,cv2,struct,sys
b=pcbnew.LoadBoard('grezza.kicad_pcb');mm=pcbnew.FromMM
W,H=580,622;G=mm(.1);O0=mm(40)
nt={n.GetNetname():n.GetNetCode() for n in b.GetNetInfo().NetsByNetcode().values()} if 0 else {}
N=b.GetNetCount()-1
P4={'VBUS','VSYS','BAT+'};P3={'+3V3','GND','LED_K','BZ_K','Q4_D'}
hw=[.075,.1,.2,.25];CL=.165
st=np.zeros((4,2,H,W),np.int32);nov=np.zeros((H,W),np.uint8)
L=[pcbnew.F_Cu,pcbnew.B_Cu]
def ras(poly):
    m=np.zeros((H*5,W*5),np.uint8)
    for i in range(poly.OutlineCount()):
        o=poly.Outline(i);pts=np.array([[(o.CPoint(j).x-O0)/G*5*256,(o.CPoint(j).y-O0)/G*5*256] for j in range(o.PointCount())]).round().astype(np.int32)
        cv2.fillPoly(m,[pts],1,shift=8)
    return m[::5,::5]>0
def put(k,l,m,n):
    a=st[k,l];a[m&(a!=0)&(a!=n)]=-1;a[m&(a==0)]=n
terms={}
for f in b.GetFootprints():
    for p in f.Pads():
        n=p.GetNetCode() or -1;th=p.GetAttribute()==pcbnew.PAD_ATTRIB_PTH;np_=p.GetAttribute()==pcbnew.PAD_ATTRIB_NPTH
        cells=[]
        for l in(0,1):
            if not(np_ or p.IsOnLayer(L[l])): continue
            for k in range(4):
                s=pcbnew.SHAPE_POLY_SET();p.TransformShapeToPolygon(s,L[l],mm(hw[k]+(CL if not np_ else .26)),mm(.005));put(k,l,ras(s),n)
            s=pcbnew.SHAPE_POLY_SET();p.TransformShapeToPolygon(s,L[l],mm(.2),mm(.005))
            if not th or 1: nov|=ras(s).astype(np.uint8)
            if n>0:
                s=pcbnew.SHAPE_POLY_SET();p.TransformShapeToPolygon(s,L[l],0,mm(.005));m=ras(s).astype(np.uint8)
                e=cv2.erode(m,np.ones((3,3),np.uint8)); m=e if e.any() else m
                c=p.GetPosition();cx,cy=round((c.x-O0)/G),round((c.y-O0)/G)
                ys,xs=np.nonzero(m);sel=abs(xs-cx)+abs(ys-cy)<=6 
                cells+= [l*W*H+y*W+x for y,x in zip(ys[sel] if sel.any() else ys,xs[sel] if sel.any() else xs)]
        if n>0: terms.setdefault(n,[]).append(cells); assert cells,(f.GetReference(),p.GetNumber())
    for g in f.GraphicalItems():
        if g.GetLayer()==pcbnew.B_Cu:
            for k in range(4):
                bb=g.GetBoundingBox();e=hw[k]+CL;t=lambda v:(v-O0)/G
                yy,xx=np.mgrid[0:H,0:W];put(k,1,(xx>t(bb.GetLeft())-e*10)&(xx<t(bb.GetRight())+e*10)&(yy>t(bb.GetTop())+1)&(yy<t(bb.GetBottom())-1),-1)
# bordo e antenna
sys.argv=['x'];S=2/30
E=np.array([(76,0),(800,0),(868,68),(868,876),(813,931),(32,931),(0,899),(0,76)])*S*10
m=np.zeros((H,W),np.uint8);cv2.fillPoly(m,[(E*256).round().astype(np.int32)],1,shift=8)
D=cv2.distanceTransform(cv2.copyMakeBorder(m,1,1,1,1,cv2.BORDER_CONSTANT,value=0),cv2.DIST_L2,5)[1:-1,1:-1]
for k in range(4):
    bad=D<(hw[k]+.35)*10
    h=int(np.ceil(hw[k]*10+.3));bad[134-h:324+h,516-h:]=True
    for l in(0,1): st[k,l][bad]=-1
with open('r.bin','wb') as f:
    f.write(struct.pack('3i',W,H,N));f.write(st.tobytes());f.write(nov.tobytes())
    for i in range(1,N+1):
        nm=b.FindNet(i).GetNetname();t=terms.get(i,[])
        # un pad con 1 sola cella di pari nome ripetuta (foro+contatto LCD) resta un terminale distinto
        f.write(struct.pack('2i',2 if nm in P4 else 1 if nm in P3 else 0,len(t)))
        for c in t: f.write(struct.pack('i',len(c)));f.write(np.array(c,np.int32).tobytes())
        # celle dei terminali sempre accessibili alla propria net
print('net',N)
for i in range(1,N+1):
    k=2 if b.FindNet(i).GetNetname() in P4 else 1 if b.FindNet(i).GetNetname() in P3 else 0
    for c in terms.get(i,[]):
        a=[st[k].reshape(-1)[q] for q in c]
        if not any(v in(0,i) for v in a): print('chiuso',i,b.FindNet(i).GetNetname())
