# Disegna i componenti sopra la scheda resa dai Gerber; posizioni e piedini letti dal .kicad_pcb
import pcbnew,re
from playwright.sync_api import sync_playwright
b=pcbnew.LoadBoard('TigerClock.kicad_pcb');W,H=57.8667,62.0667
m=lambda v:(W-(v.x/1e6-40),v.y/1e6-40)
D='#23262b';BODY={ # impronta: lunghezza lungo l'asse dei pad, larghezza, colore
'R_0603_1608Metric':(1.6,.8,'#1b1c20'),'C_0603_1608Metric':(1.6,.8,'#b99a6b'),'C_0805_2012Metric':(2,1.25,'#b99a6b'),'C_1210_3225Metric':(3.2,2.5,'#b99a6b'),
'D_SMA':(4.3,2.6,D),'D_SOD-123':(2.7,1.6,D)}
R0={'100k':'104','470k':'474','10k':'103','5.1k':'512','4.7k':'472','330':'331','150k':'154','100':'101','56':'560'}
o=[];t=lambda x,y,s,h,c='#e8eaed',r=0,w=500:o.append(f'<text x="{x:.3f}" y="{y:.3f}" font-size="{h}" fill="{c}" font-weight="{w}" text-anchor="middle" dominant-baseline="central" font-family="DejaVu Sans,Arial" transform="rotate({r} {x:.3f} {y:.3f})">{s}</text>')
rc=lambda x,y,w,h,c,r=.1,e='':o.append(f'<rect x="{x-w/2:.3f}" y="{y-h/2:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{r}" fill="{c}" {e}/>')
ci=lambda x,y,r,c,e='':o.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{r}" fill="{c}" {e}/>')
S='filter="url(#om)"';n=0
for f in b.GetFootprints():
    ref=f.GetReference();fp=str(f.GetFPID().GetLibItemName());val=f.GetValue();x,y=m(f.GetPosition())
    P={p.GetNumber():m(p.GetPosition()) for p in f.Pads()}
    if ref in('U1','U2','J1','RV1','SW2','SW3','BZ1','J3') or fp in BODY or fp.startswith(('SOT','LED_')): n+=1
    else: continue
    if fp in BODY:
        L,w,c=BODY[fp];(x1,y1),(x2,y2)=P['1'],P['2'];hz=abs(x2-x1)>abs(y2-y1);sg=1 if (x1-x2 if hz else y1-y2)>0 else -1
        box=lambda d,l,ww,cc,e='':rc(x+(d if hz else 0),y+(0 if hz else d),l if hz else ww,ww if hz else l,cc,.06,e)
        if fp[0]=='D':
            box(0,L+.9,w*.55,'#c9ccd1');box(0,L,w,c,S);box(sg*L*.34,L*.12,w,'#d9dce0');t(x,y,{'D1':'SS34','D5':'SS34'}.get(ref,'T4'),.75,r=0 if hz else 90)
        else:
            box(0,L,w,'#d5d8dc',S);box(0,L*.62,w,c)
            if fp[0]=='R' and val in R0: t(x,y,R0[val],.42,r=0 if hz else 90)
    elif fp.startswith('SOT'):
        ps=list(P.values());hz=len({round(p[0],1) for p in ps})==2   # piedini a sinistra/destra
        for a,c in ps: rc(a+( .25 if a<x else -.25)*hz,c+(.25 if c<y else -.25)*(not hz),1.0 if hz else .42,.42 if hz else 1.0,'#c9ccd1',.05)
        rc(x,y,1.6 if hz else 2.9,2.9 if hz else 1.6,D,.12,S);a,c=P['1'];ci(x+(a-x)*.42,y+(c-y)*(.75 if hz else .42) if hz else y+(c-y)*.42,.14,'#8b9098')
        t(x,y,{'Q4':'A09T','Q5':'A09T','U5':'TLV755','U6':'REG710','U7':'UL26'}[ref],.55,r=90 if hz else 0)
    elif ref=='U1':
        xs=[p[0] for p in P.values()];cx=max(xs)+.0;   # antenna a sinistra in questa vista
        x0,y0=x,y;bx=0.15;rc(bx+12.75,y,25.5,18,'#14181c',.1,S)
        rc(bx+6.3+9.2,y,17.6,15.8,'#c3c7cc',.5,'stroke="#8d939b" stroke-width=".12"');t(bx+15.5,y-3.2,'ESPRESSIF',1.5,'#4a5058',w=700);t(bx+15.5,y,'ESP32-S3-WROOM-1',1.35,'#4a5058',w=700);t(bx+15.5,y+2.6,'N8',1.2,'#4a5058')
        d=f'M{bx+5.3} {y+7.6}';yy=y+7.6
        for k in range(6): d+=f' H{bx+.9} V{yy-1.3} H{bx+4.6} V{yy-2.6}';yy-=2.6
        o.append(f'<path d="{d}" fill="none" stroke="#b98a3c" stroke-width=".5"/>')
    elif ref=='U2':
        for a,c in P.values():
            hz=abs(a-x)>abs(c-y);rc(a-(.35 if a>x else -.35)*hz,c-(.35 if c>y else -.35)*(not hz),1.1 if hz else .18,.18 if hz else 1.1,'#c9ccd1',.02)
        rc(x,y,10,10,D,.2,S);a,c=P['1'];ci(x+(4.1 if a>x else -4.1),y+(4.1 if c>y else -4.1),.45,'#14161a');t(x,y-1.4,'HOLTEK',1.5,w=700);t(x,y+.9,'HT16C24A',1.4)
    elif ref=='J1':
        rc(x,y,7.35,8.94,'#c6cacf',.5,S+' stroke="#8d939b" stroke-width=".12"');rc(x,y-2.4,1.6,.5,'#9aa0a8');rc(x,y+2.4,1.6,.5,'#9aa0a8');t(x,y,'USB-C',1.2,'#565c64',90,700)
    elif ref=='RV1': rc(x,y,3,3.6,'#e9e4d2',.2,S);ci(x,y,1.25,'#c9ccd1','stroke="#8d939b" stroke-width=".1"');rc(x,y,1.9,.35,'#6d737b',0);rc(x,y,.35,1.9,'#6d737b',0)
    elif ref[:2]=='SW': rc(x,y,4.2,1,'#c9ccd1',.05);rc(x,y,3,2.5,'#d5d8dc',.15,S);ci(x,y,.75,'#2b2e33');t(x,y-2.1,val,.7,'#fff')
    elif fp.startswith('LED_'): pass
    elif ref=='J3':
        cx=P['2'][0];cx_j3=cx;rc(cx,-.7,3.0,1.9,'#9aa0a8',.5,S);rc(cx,2.6,6.2,4.6,'#2b2e33',.25,S);rc(cx,1.0,6.2,1.1,'#c9ccd1',.1);t(cx,3.2,'TASTO',1.0,'#e8eaed',w=700)
    elif ref=='BZ1':
        cx,cy=(P['1'][0]+P['2'][0])/2,(P['1'][1]+P['2'][1])/2;cx_bz,cy_bz=cx,cy;ci(cx,cy,6,'#191b1f',S);ci(cx,cy,5.2,'#22252a');ci(cx,cy,1.1,'#050506');t(cx-.2,cy+3.4,'BUZZER',1,'#8b9098')
t(0,0,'',1)
print('componenti disegnati',n);assert n==54,n
s=open('base_bottom.svg').read()
df='<defs><filter id="om" x="-30%" y="-30%" width="170%" height="170%"><feDropShadow dx=".18" dy=".25" stdDeviation=".22" flood-opacity=".55"/></filter></defs>'
pulito=re.sub(r'^<\?xml[^>]*>\s*','',s)
con=pulito.replace('</svg>',df+''.join(o)+'</svg>')
con=re.sub(r'viewBox="[^"]+"','viewBox="-3.5 -2.3 65 65.6"',con,1);con=re.sub(r'<svg([^>]*?) width="[^"]*"',r'<svg\1',con,1);con=re.sub(r'(<svg[^>]*?) height="[^"]*"',r'\1',con,1)
fr=re.sub(r'^<\?xml[^>]*>\s*','',open('base_top.svg').read());fr=re.sub(r'viewBox="[^"]+"','viewBox="-3.5 -2.3 65 65.6"',fr,1);fr=re.sub(r'(<svg[^>]*?) width="[^"]*"',r'\1',fr,1);fr=re.sub(r'(<svg[^>]*?) height="[^"]*"',r'\1',fr,1)
# lato LCD: cio' che sta sul retro e sporge dal bordo si vede da dietro la scheda
dietro=('<defs><clipPath id="fuori"><path d="M-9 -9H70V0H0V70H-9Z"/></clipPath></defs><g clip-path="url(#fuori)">' f'<circle cx="{W-cx_bz:.3f}" cy="{cy_bz:.3f}" r="6" fill="#191b1f"/><rect x="{W-cx_j3-1.5:.3f}" y="-1.65" width="3" height="2.5" rx=".4" fill="#23262b"/></g>')
fr=re.sub(r'(<svg[^>]*>)',lambda k:k[1]+dietro,fr,1)
css='<style>body{margin:0;background:#eef2f6}svg{width:1800px;height:1800px;display:block}</style>'
with sync_playwright() as p:
    br=p.chromium.launch();g=br.new_page(viewport={'width':1800,'height':1800})
    for nome,v in(('TigerClock_v0.1_montata_retro',con),('TigerClock_v0.1_lato_LCD',fr)):
        g.set_content(css+v);g.screenshot(path=f'out/{nome}.png')
    br.close()
