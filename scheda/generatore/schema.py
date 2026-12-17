# Genera TigerClock.kicad_sch dai collegamenti reali della scheda e controlla che le due reti coincidano:
#   python3 schema.py   (serve KiCad 7 con le sue librerie)
import pcbnew,re,uuid,subprocess,collections,xml.etree.ElementTree as ET
b=pcbnew.LoadBoard('TigerClock.kicad_pcb');FP={f.GetReference():f for f in b.GetFootprints()}
net={r:{p.GetNumber():p.GetNetname() if not p.GetNetname().startswith('unconnected') else '' for p in f.Pads() if p.GetNumber()} for r,f in FP.items()}
K=lambda n:[int(x) if x.isdigit() else x for x in re.findall(r'\d+|\D+',n)]
ID=lambda s:str(uuid.uuid5(uuid.NAMESPACE_URL,'tigerclock/'+s))
libs={};lib=[];out=[];G=2.54;fx='(effects (font (size 1.27 1.27))%s)'
def blocco(t,i):
    d=0;q=False
    for j in range(i,len(t)):
        c=t[j]
        if c=='"' and t[j-1]!='\\': q=not q
        elif not q: d+=(c=='(')-(c==')')
        if d==0 and j>i: return t[i:j+1]
def ufficiale(l,n):
    if l+':'+n not in libs:
        s=blocco(T:=open(f'/usr/share/kicad/symbols/{l}.kicad_sym').read(),T.index(f'(symbol "{n}"'))
        libs[l+':'+n]={m[3]:(float(m[0]),float(m[1]),int(float(m[2]))) for m in re.findall(r'\(pin \w+ \w+ \(at ([\d.-]+) ([\d.-]+) ([\d.-]+)\).*?\(number "(\w+)"',s,re.S)}
        lib.append(s.replace(f'(symbol "{n}"',f'(symbol "{l}:{n}"',1))
    return l+':'+n
def scatola(ref,sin,des,w=25.4):            # sin/des = [(numero, nome)], None = spazio vuoto
    n='TigerClock:'+ref;h=(max(len(sin),len(des))+1)*G;p={};s=''
    for lato,v in((-1,sin),(1,des)):
        for i,x in enumerate(v):
            if not x: continue
            y=h/2-(i+1)*G;a=0 if lato<0 else 180;p[x[0]]=(lato*(w/2+G),y,a)
            s+=f'(pin passive line (at {lato*(w/2+G)} {y:.2f} {a}) (length 2.54) (name "{x[1]}" {fx%""}) (number "{x[0]}" {fx%""}))'
    libs[n]=p;lib.append(f'(symbol "{n}" (in_bom yes) (on_board yes) (property "Reference" "U" (at 0 0 0) {fx%""}) (property "Value" "" (at 0 0 0) {fx%""}) (symbol "{ref}_1_1" (rectangle (start {-w/2} {h/2:.2f}) (end {w/2} {-h/2:.2f}) (stroke (width 0.254) (type default)) (fill (type background))) {s}))')
    return n,h
def filo(a,c,d,e): out.append(f'(wire (pts (xy {a:.2f} {c:.2f}) (xy {d:.2f} {e:.2f})) (stroke (width 0) (type default)) (uuid {ID(f"w{a}{c}{d}{e}")}))')
def etichetta(n,x,y,a):
    g=a in(180,270);out.append(f'(label "{n}" (at {x:.2f} {y:.2f} {a}) (effects (font (size 1.27 1.27)) (justify {"right" if g else "left"} bottom)) (uuid {ID(f"l{n}{x}{y}")}))')
def testo(t,x,y,h=2.5): out.append(f'(text "{t}" (at {x:.2f} {y:.2f} 0) (effects (font (size {h} {h}) bold) (justify left bottom)) (uuid {ID(t)}))')
fatti=set()
def metti(ref,lid,x,y,rot=0,alto=None,salta=()):
    x=round(x/1.27)*1.27;y=round(y/1.27)*1.27;f=FP[ref];fatti.add(ref);alto=alto if alto is not None else 3.2
    val=f.GetValue().replace('"','');t=lambda k,v,dy,h='':f'(property "{k}" "{v}" (at {x:.2f} {y+dy:.2f} {rot}) {fx%h})'
    out.append(f'(symbol (lib_id "{lid}") (at {x:.2f} {y:.2f} {rot}) (unit 1) (in_bom yes) (on_board yes) (dnp no) (uuid {ID(ref)}) {t("Reference",ref,-alto-1.9)} {t("Value",val,-alto," hide" if ref[:3] in("LCD","JP_") else "")} {t("Footprint",f.GetFPIDAsString(),0," hide")} '+''.join(f'(pin "{p}" (uuid {ID(ref+"p"+p)}))' for p in libs[lid])+f'(instances (project "TigerClock" (path "/{ID("foglio")}" (reference "{ref}") (unit 1)))))')
    assert set(libs[lid])==set(net[ref]),(ref,set(libs[lid])^set(net[ref]))
    for p,(px,py,a) in libs[lid].items():
        X,Y=(x+px,y-py) if rot==0 else (x-py,y-px);D=(a+rot+180)%360;n=net[ref][p]
        if p in salta: continue
        if not n: out.append(f'(no_connect (at {X:.2f} {Y:.2f}) (uuid {ID(ref+"nc"+p)}))');continue
        dx,dy={0:(1,0),180:(-1,0),90:(0,-1),270:(0,1)}[D];filo(X,Y,X+dx*G,Y+dy*G);etichetta(n,X+dx*G,Y+dy*G,D)
    return x,y
TIPO={'R':('Device','R',90),'C':('Device','C',90)}
def piccolo(r,x,y):
    l,n,a={'TH1':('Device','Thermistor_NTC',90),'D1':('Device','D_Schottky',0),'D5':('Device','D_Schottky',0),'D2':('Device','D',0),'SW2':('Switch','SW_Push',0),'SW3':('Switch','SW_Push',0)}.get(r) or TIPO[r[0]]
    metti(r,ufficiale(l,n),x,y,a)
def griglia(rr,x,y,col=1,dx=43.18,dy=12.7):
    for i,r in enumerate(rr): piccolo(r,x+i%col*dx,y+i//col*dy)
def ic(ref,x,y,sin,des,nomi={},w=25.4):
    l=lambda v:[v_ and (v_,nomi.get(v_,v_)) for v_ in v];lid,h=scatola(ref,l(sin),l(des),w);metti(ref,lid,x,y+h/2,alto=h/2+1.2);return h
def riquadro(t,x,y,w,h):
    testo(t,x+2.5,y+5.5);out.append(f'(rectangle (start {x} {y}) (end {x+w} {y+h}) (stroke (width 0.2) (type dash)) (fill (type none)) (uuid {ID("q"+t)}))')
# ---- gruppi
riquadro('USB-C e protezione',12,12,98,112)
ic('J1',45,26,sorted(net['J1'],key=K),[],{k:v for k,v in net['J1'].items() if v}|{'A8':'SBU1','B8':'SBU2'},20.32);griglia(['R1','R2','C1'],87,30)
ic('U7',60,90,['1','2','3'],['6','5','4'],{'1':'I/O1','2':'GND','3':'I/O2','4':'I/O2','5':'VBUS','6':'I/O1'})
riquadro('Alimentazione: USB oppure 3 AAA, separate da due Schottky',115,12,138,112)
ic('BAT1',140,28,[],['1','2'],{'1':'+','2':'-'},12.7);ic('U5',212,28,['1','3','2'],['5','4'],{'1':'IN','3':'EN','2':'GND','5':'OUT','4':'NC'})
griglia(['D1','D5','C15','C4','C5','C9','R9','R30','R19','R20'],142,56,3,44.45,15.24)
riquadro('ESP32-S3',258,12,120,158)
import functools
RF=open('/usr/share/kicad/symbols/RF_Module.kicad_sym').read();E=blocco(RF,RF.index('(symbol "ESP32-S3-WROOM-1"'));en=dict((n,m) for m,n in re.findall(r'\(name "([^"]+)".*?\(number "(\w+)"',E,re.S))
u1=sorted(net['U1'],key=K);ic('U1',318,26,u1[:21],u1[21:],{k:en.get(k,'GND') for k in u1},40.64);griglia(['C6','C7','R10','C8','SW2','SW3'],292,104,2,50.8,17.78)
riquadro('Tasti e tocco',12,129,98,122)
ic('P1',30,141,[],['1','2','3','4'],w=12.7);ic('SW1',80,141,[],['1','2'],w=12.7);ic('J3',80,158,[],['1','2','3'],w=12.7);griglia([f'R{i}' for i in range(11,19)],38,186,2,45.72,15.24)
riquadro('Retroilluminazione e buzzer',115,129,138,122)
for r,x,y in(('Q4',140,150),('Q5',140,178)): metti(r,ufficiale('Device','Q_NMOS_GSD'),x,y,alto=13)
griglia(['R25','R26','R27','R28','R29','D2'],178,146,2,44.45,15.24)
ic('BZ1',136,204,[],['1','2'],{'1':'+','2':'-'},12.7)
for i,r in enumerate(['LED1','LED3','LED2','LED4']): ic(r,172+i%2*40,202+i//2*16,[],['1'],w=12.7)
riquadro('Temperatura',258,175,120,30);griglia(['R21','TH1'],292,194,2,50.8)
riquadro('Contrasto LCD (5 V regolabili)',258,210,120,78)
ic('U6',285,223,['5','3','2'],['1','6','4'],{'1':'OUT','2':'GND','3':'EN','4':'C-','5':'IN','6':'C+'});metti('RV1',ufficiale('Device','R_Potentiometer'),345,230,alto=13)
griglia(['C11','C12','C13','C14','R24'],292,252,2,50.8,12.7)
riquadro('Driver LCD HT16C24A',383,12,199,158)
u2=sorted(net['U2'],key=K);ic('U2',430,26,u2[:40],u2[40:],{'1':'VDD','2':'SDA','3':'SCL','4':'VSS','80':'VLCD'}|{str(5+i):f'COM{i}' for i in range(8)}|{k:v for k,v in net['U2'].items() if v.startswith('SEG')},33.02)
griglia(['C10','R22','R23'],520,34);testo('Fori per i fili verso i COM',480,78,1.6)
for i in range(8): ic(f'C{i}_',500+i%2*40,86+i//2*18,[],['1'],w=10.16)
riquadro('LCD: 56 contatti, ognuno con un ponticello tagliabile',12,291,570,82)
J=ufficiale('Jumper','SolderJumper_2_Bridged')
for i in range(56):
    n=('T' if i<28 else 'B')+str(i%28+1);x=34+i//7*70;y=307+i%7*10.2
    c,_=scatola('LCD_'+n,[],[('1','1')],7.62);a,y=metti('LCD_'+n,c,x,y,alto=3,salta=('1',));j,_=metti('JP_'+n,J,x+30,y,alto=2.4,salta=('1',))
    p=a+libs[c]['1'][0];filo(p,y,j+libs[J]['1'][0],y);etichetta('LCD_'+n,p,y,0)
mancano={r for r in FP if not re.fullmatch(r'H\d',r)}-fatti;assert not mancano,mancano
open('TigerClock.kicad_sch','w').write(f'(kicad_sch (version 20230121) (generator eeschema) (uuid {ID("foglio")}) (paper "A2") (title_block (title "TigerClock") (rev "0.1") (company "Fast0n") (comment 1 "Scheda per sveglia Flying Tiger BG7014. I collegamenti con lo stesso nome sono uniti."))\n(lib_symbols {" ".join(lib)})\n'+'\n'.join(out)+'\n(sheet_instances (path "/" (page "1"))))\n')
# ---- confronto con la scheda
subprocess.run(['kicad-cli','sch','export','netlist','--format','kicadxml','-o','/tmp/n.xml','TigerClock.kicad_sch'],check=True,stdout=subprocess.DEVNULL)
S={frozenset((n.get('ref'),n.get('pin')) for n in x) for x in ET.parse('/tmp/n.xml').iter('net')};S={s for s in S if len(s)>1}
d=collections.defaultdict(set)
for r in net:
    for p,n in net[r].items():
        if n: d[n].add((r,p))
D={frozenset(v) for v in d.values() if len(v)>1}
if S!=D:
    for x in list(D-S)[:6]: print('solo scheda',sorted(x)[:8])
    for x in list(S-D)[:6]: print('solo schema',sorted(x)[:8])
    raise SystemExit('RETI DIVERSE')
print('SCHEMA OK:',len(D),'reti uguali alla scheda,',len(fatti),'componenti')
