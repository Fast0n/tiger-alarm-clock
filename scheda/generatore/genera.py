# Genera la scheda TigerClock: posizioni prese dalla foto della BG7014 (S = mm per pixel)
import pcbnew, sys
S=2.0/30                      # passo del connettore P1 = 2,0 mm
OX=OY=40.0
mm=pcbnew.FromMM
def V(x,y): return pcbnew.VECTOR2I(mm(OX+x),mm(OY+y))
P=lambda px,py:(px*S,py*S)
b=pcbnew.CreateEmptyBoard()
ds=b.GetDesignSettings()
ds.m_TrackMinWidth=mm(.15);ds.m_ViasMinSize=mm(.5);ds.m_MinThroughDrill=mm(.3);ds.m_MinClearance=mm(.13)
ds.m_CopperEdgeClearance=mm(.3);ds.m_HoleClearance=mm(.2);ds.m_HoleToHoleMin=mm(.25)
ds.SetBoardThickness(mm(1.6))
nc=ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(mm(.15));nc.SetTrackWidth(mm(.15));nc.SetViaDiameter(mm(.5));nc.SetViaDrill(mm(.3))
nets={}
def net(n):
    if n not in nets:
        x=pcbnew.NETINFO_ITEM(b,n);b.Add(x);nets[n]=x
    return nets[n]
FP='/usr/share/kicad/footprints/'
parts={}
def add(ref,lib,name,val,x,y,rot,con,back=True,attr=None):
    f=pcbnew.FootprintLoad(FP+lib+'.pretty',name)
    assert f,name
    f.SetFPID(pcbnew.LIB_ID(lib,name))
    for z in list(f.Zones()): f.Remove(z)      # zona antenna ridefinita sotto
    f.SetReference(ref);f.SetValue(val);b.Add(f);f.SetPosition(V(x,y))
    if back: f.Flip(V(x,y),False)
    f.SetOrientationDegrees(rot)
    f.Value().SetVisible(False)
    f.Reference().SetTextSize(pcbnew.VECTOR2I(mm(.7),mm(.7)));f.Reference().SetTextThickness(mm(.11))
    f.SetOrientationDegrees(rot)
    if name[:2] in('R_','C_','LE') and back:
        if name[5:6]=='6' or name.startswith('LED') or name[2:6]=='0603':
            f.Reference().SetTextSize(pcbnew.VECTOR2I(mm(.5),mm(.5)));f.Reference().SetTextThickness(mm(.09))
            vert=rot%180==90
            f.Reference().SetPosition(V(x,y) if False else V(x+(0 if vert else 0),y+(1.65 if vert else 1.0)))
            f.Reference().SetTextAngleDegrees(rot if vert else 0);f.Reference().SetKeepUpright(True)
    seen=set()
    for p in f.Pads():
        if p.GetDrillSize().x==mm(.2): p.SetDrillSize(pcbnew.VECTOR2I(mm(.3),mm(.3)))
        n=p.GetNumber()
        if n in con and con[n]: p.SetNet(net(con[n]));seen.add(n)
    miss=set(con)-seen-{k for k in con if not con[k]}
    assert not miss,(ref,miss)
    if attr is not None: f.SetAttributes(attr)
    parts[ref]=(val,name,con);return f
R=lambda r,v,x,y,a,n1,n2:add(r,'Resistor_SMD','R_0603_1608Metric',v,x,y,a,{'1':n1,'2':n2})
C=lambda r,v,x,y,a,n1,n2='GND',s='0603_1608':add(r,'Capacitor_SMD',f'C_{s}Metric',v,x,y,a,{'1':n1,'2':n2})
# --- contorno
O=[(76,0),(800,0),(868,68),(868,876),(813,931),(32,931),(0,899),(0,76)]
for i in range(8):
    s=pcbnew.PCB_SHAPE(b);s.SetShape(pcbnew.SHAPE_T_SEGMENT);s.SetLayer(pcbnew.Edge_Cuts);s.SetWidth(mm(.1))
    s.SetStart(V(*P(*O[i])));s.SetEnd(V(*P(*O[(i+1)%8])));b.Add(s)
# --- impronte fatte in casa
def custom(ref,val,x,y,pads,attr=pcbnew.FP_EXCLUDE_FROM_BOM|pcbnew.FP_EXCLUDE_FROM_POS_FILES,txt=None,side='B'):
    f=pcbnew.FOOTPRINT(b);f.SetReference(ref);f.SetValue(val);f.SetPosition(V(x,y));f.SetAttributes(attr)
    f.Value().SetVisible(False);f.Reference().SetVisible(txt is not None)
    f.SetFPID(pcbnew.LIB_ID('TigerClock',ref))
    f.Reference().SetTextSize(pcbnew.VECTOR2I(mm(.7),mm(.7)));f.Reference().SetTextThickness(mm(.11))
    if txt:
        f.Reference().SetPosition(V(*txt));f.Reference().SetLayer(pcbnew.B_SilkS);f.Reference().SetMirrored(True)
    con={}
    for n,kind,px,py,w,h,d,nt in pads:
        p=pcbnew.PAD(f);p.SetNumber(n)
        if kind=='np':
            p.SetAttribute(pcbnew.PAD_ATTRIB_NPTH);p.SetShape(pcbnew.PAD_SHAPE_CIRCLE);p.SetLayerSet(p.UnplatedHoleMask())
        elif kind=='th':
            p.SetAttribute(pcbnew.PAD_ATTRIB_PTH);p.SetShape(pcbnew.PAD_SHAPE_CIRCLE);p.SetLayerSet(p.PTHMask())
        else:
            p.SetAttribute(pcbnew.PAD_ATTRIB_SMD);p.SetShape(pcbnew.PAD_SHAPE_RECT)
            l=pcbnew.LSET()
            for k in ((pcbnew.F_Cu,pcbnew.F_Mask) if kind=='F' else (pcbnew.B_Cu,pcbnew.B_Mask)): l.AddLayer(k)
            p.SetLayerSet(l)
        p.SetSize(pcbnew.VECTOR2I(mm(w),mm(h)))
        if d: p.SetDrillSize(pcbnew.VECTOR2I(mm(d),mm(d)))
        f.Add(p);p.SetPosition(V(px,py));p.SetPos0(p.GetPosition()-f.GetPosition())
        if nt: p.SetNet(net(nt));con[n]=nt
    b.Add(f);parts[ref]=(val,'',con);return f
def text(t,x,y,h=.8,layer=pcbnew.B_SilkS,rot=0):
    q=pcbnew.PCB_TEXT(b);q.SetText(t);q.SetPosition(V(x,y));q.SetLayer(layer);q.SetTextSize(pcbnew.VECTOR2I(mm(h),mm(h)))
    q.SetTextThickness(mm(h*.16));q.SetTextAngleDegrees(rot)
    if layer==pcbnew.B_SilkS: q.SetMirrored(True)
    b.Add(q)
for i,(x,y) in enumerate([(90,65.2),(300.9,68.3),(569.3,69.9),(778,70),(180.9,81.4),(600.3,856.2),(736.2,869.2),(435.2,871),(134.7,875.3)],1):
    X,Y=P(x,y);custom(f'H{i}','Foro 2,0',X,Y,[('','np',X,Y,2,2,2,None)])
# --- LCD: 28+28 contatti passo 1,8; foro di prelievo e ponticello tagliabile sul retro
def lcd(prefix,x0,yc,d,pin0,step):
    for i in range(28):
        x=x0+1.8*i;n=f'{prefix}{i+1}';pin=pin0+step*i;seg=f'SEG{pin-9}'
        LCDMAP[n]=(pin,seg)
        yt=yc+2.2*d;yj=yc+3.7*d
        custom(f'LCD_{n}','Contatto LCD',x,yc,[('1','F',x,yc,.9,2.2,0,'LCD_'+n),('1','th',x,yt,1.0,1.0,.6,'LCD_'+n)])
        f=custom(f'JP_{n}','Ponticello chiuso, tagliabile',x,yj,[('1','B',x,yj-.42*d,.9,.5,0,'LCD_'+n),('2','B',x,yj+.42*d,.9,.5,0,seg)])
        s=pcbnew.FP_SHAPE(f);s.SetShape(pcbnew.SHAPE_T_SEGMENT);s.SetWidth(mm(.25));s.SetLayer(pcbnew.B_Cu)
        s.SetStart(V(x,yj-.42*d));s.SetEnd(V(x,yj+.42*d));s.SetLocalCoord()
        f.Add(s);f.AddNetTiePadGroup('1,2')
        m=pcbnew.FP_SHAPE(f);m.SetShape(pcbnew.SHAPE_T_SEGMENT);m.SetWidth(mm(.45));m.SetLayer(pcbnew.B_Mask)
        m.SetStart(V(x,yj-.3*d));m.SetEnd(V(x,yj+.3*d));m.SetLocalCoord();f.Add(m)
LCDMAP={}
XT=84*S;XB=84*S
lcd('T',XT,117.5*S,+1,13,+1)          # fila alta, sinistra->destra: pin 13..40
lcd('B',XB,820.8*S,-1,79,-1)        # fila bassa, sinistra->destra: pin 79..52
# --- punti originali
for n,x,y,nt in [('1',52.2,395.4,'LED_K'),('3',101.5,393.9,'LED_K'),('2',50.8,448.5,'VSYS'),('4',100.8,444.6,'VSYS')]:
    X,Y=P(x,y);custom('LED'+n,'Filo LED',X,Y,[('1','th',X,Y,1.5,1.5,.8,nt)])
text('LED-',9.2,26.3,.7);text('LED+',9.2,29.8,.7)
custom('P1','Connettore originale passo 2,0',*P(343,287),[(str(i+1),'th',343*S+2*i,287*S,1.4,1.8 if 0 else 1.4,.8,f'P1_{i+1}') for i in range(4)],txt=(26,21.0))
text('1',22.9,20.6,.6);text('4',28.9,20.6,.6)
custom('SW1','Interruttore originale',*P(375,550),[('1','th',*P(375,551),1.8,1.8,1.0,'GND'),('2','th',*P(430,578),1.8,1.8,1.0,'SW1_A')],txt=(27,40.2))
custom('J3','Pulsante laterale in alto',*P(437,13),[('1','th',*P(401,46),1.9,1.9,1.0,'TOP_1'),('2','th',*P(437,15),1.4,1.4,.8,'TOP_2'),('3','th',*P(471,46),1.9,1.9,1.0,'TOP_3')],txt=(33.6,2.6))
bz=custom('BZ1','CEM-1203(42)',*P(53.5,664.5),[('1','th',*P(52,714),1.8,1.8,.9,'VSYS'),('2','th',*P(55,618),1.8,1.8,.9,'BZ_K')],attr=pcbnew.FP_THROUGH_HOLE,txt=(8,44.3))
text('+',3.5,49.4,.9)
custom('BAT1','3xAAA',*P(101,503),[('1','th',*P(140.7,499.2),2.0,2.0,1.0,'BAT+'),('2','th',*P(61.4,506.2),2.0,2.0,1.0,'GND')])
text('+',11.3,33.3,1.1);text('-',2.2,33.8,1.1);text('3xAAA',5.2,35.6,.8);text('TASTO SOPRA',29.1,4.6,.6);text('NO RICARICA',5.2,36.9,.6)
# --- USB-C e carica
USB=add('J1','Connector_USB','USB_C_Receptacle_HRO_TYPE-C-31-M-12','TYPE-C-31-M-12',4.0,19.2,90,
 {k:v for k,v in {'A1':'GND','A4':'VBUS','A5':'CC1','A6':'USB_DP','A7':'USB_DM','A9':'VBUS','A12':'GND','B1':'GND','B4':'VBUS','B5':'CC2','B6':'USB_DP','B7':'USB_DM','B9':'VBUS','B12':'GND','S1':'GND'}.items()})
exec(open('posiz.py').read())
# --- antenna: niente rame
z=pcbnew.ZONE(b);z.SetIsRuleArea(True);z.SetDoNotAllowTracks(True);z.SetDoNotAllowVias(True);z.SetDoNotAllowCopperPour(True);z.SetDoNotAllowPads(False);z.SetDoNotAllowFootprints(False)
l=pcbnew.LSET();l.AddLayer(pcbnew.F_Cu);l.AddLayer(pcbnew.B_Cu);z.SetLayerSet(l)
o=z.Outline();o.NewOutline()
for x,y in [(51.6,13.4),(57.8,13.4),(57.8,32.4),(51.6,32.4)]: o.Append(V(x,y))
b.Add(z)
text('TigerClock v0.1',14.5,60.4,.9);text('Fast0n',40.5,59.6,1.6);text('TigerClock v0.1 - lato LCD',29,30,1.2,pcbnew.F_SilkS)
for i in range(28):
    if i%9==0 or i==27:
        text(f'T{i+1}',XT+1.8*i,5.6 if i not in(0,) else 5.6,.7,pcbnew.F_SilkS)
        text(f'B{i+1}',XB+1.8*i,57.0,.7,pcbnew.F_SilkS)
if __name__=='__main__':
    b.BuildListOfNets()
    pcbnew.SaveBoard('grezza.kicad_pcb',b)
    import json;json.dump({'parts':parts,'lcd':LCDMAP},open('dati.json','w'))
    print(len(parts),len(nets),pcbnew.ExportSpecctraDSN(b,'t.dsn'))
