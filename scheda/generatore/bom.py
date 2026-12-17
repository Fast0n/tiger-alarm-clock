import json,csv,re,collections,openpyxl
from openpyxl.styles import Font
D=json.load(open('dati.json'))['parts']
MPN={'ESP32-S3-WROOM-1-N8':('Espressif','Wi-Fi/BLE module, PCB antenna'),'HT16C24A-80LQFP':('Holtek','I2C LCD driver, LQFP-80 10x10 0.4mm pitch. Alternative: HT16C24 80LQFP, same pinout'),'TP4056':('NanJing Top Power','Li-ion charger, SOP-8 with exposed pad'),
'DW01A':('Puolop / Fortune','Cell protection, SOT-23-6'),'FS8205A':('Fortune','Dual N-MOSFET, TSSOP-8 (1,8=D 2,3=S1 4=G1 5=G2 6,7=S2). Any 8205A TSSOP-8 with this pinout is OK'),'TLV75533PDBVR':('Texas Instruments','LDO 3.3V 500mA low Iq'),
'REG71050DDCR':('Texas Instruments','5 V regulated charge pump'),'USBLC6-2SC6':('STMicroelectronics','USB ESD protection'),'AO3401A':('AOS','P-MOSFET'),'AO3400A':('AOS','N-MOSFET'),'SS34':('any','Schottky diode 3A 40V SMA'),'1N4148W':('any','Switching diode SOD-123'),
'TYPE-C-31-M-12':('Korean Hroparts Elec','USB-C 16 pin'),'B2B-PH-K-S':('JST','2-pin 2.0mm battery header'),'nSMD150 1.5A':('any','Resettable fuse 1206, Ihold 1.5A, >=6V'),'TC33X-2-104E 100k':('Bourns','100k SMD trimmer'),'CEM-1203(42)':('CUI Devices','Passive magnetic buzzer 12mm, 6.5mm pitch'),
'RESET':('Omron','Tactile switch'),'BOOT':('Omron','Tactile switch'),'NTC 10k B3950':('any','NTC thermistor 10k B3950 0603 1%')}
FIX={'TC33X-2-104E 100k':'TC33X-2-104E','RESET':'B3U-1000P','BOOT':'B3U-1000P','nSMD150 1.5A':'PTC 1206 1.5A'}
P={r['Ref']:r for r in csv.DictReader(open('pos.csv'))}
g=collections.defaultdict(list)
for r,(v,fp,_) in D.items():
    if r.startswith(('JP_','LCD_','H','LED','P1','SW1','J3','BAT')) or re.fullmatch(r'C\d_',r): continue
    if r!='J2' and r!='BZ1': assert r in P,r
    g[(FIX.get(v,v),fp)].append(r)
key=lambda r:(re.sub(r'\d','',r),int(re.sub(r'\D','',r)))
wb=openpyxl.Workbook();w=wb.active;w.title='BOM'
w.append(['Item #','Designator','Qty','Manufacturer','Mfg Part #','Description / Value','Package/Footprint','Type','Your Instructions / Notes'])
n=0
for (v,fp),rs in sorted(g.items(),key=lambda k:key(sorted(k[1],key=key)[0])):
    rs.sort(key=key);n+=1;raw=D[rs[0]][0];m=MPN.get(raw)
    if m: man,desc=m;mp=v
    else:
        man='any';mp='';desc=v.replace('LED rosso (in carica)','LED red').replace('LED verde (carica finita)','LED green')+(' 1%' if rs[0][0]=='R' else '')
        if rs[0][0]=='C': desc=v+(' 6.3V+ X5R' if '100uF' in v else ' 10V+ X5R/X7R' if 'uF' in v else ' 25V X7R')
    th=rs[0] in('J2','BZ1')
    w.append([n,','.join(rs),len(rs),man,mp,desc,fp or 'THT 12mm P6.5',('Thru-Hole' if th else 'SMD'),'Bottom side'])
for c in w[1]: c.font=Font(bold=True)
for c,l in zip('ABCDEFGHI',[7,36,5,22,24,60,46,11,16]): w.column_dimensions[c].width=l
wb.save('out/BOM_TigerClock.xlsx')
with open('out/Centroid_TigerClock.csv','w',newline='') as f:
    o=csv.writer(f);o.writerow(['Designator','Value','Footprint','Mid X (mm)','Mid Y (mm)','Rotation','Layer'])
    inb={r for rs in g.values() for r in rs}
    for r in sorted(P,key=lambda r:key(r) if re.search(r'\d',r) else (r,0)):
        if r in inb and r not in('J2','BZ1'): q=P[r];o.writerow([r,q['Val'],q['Package'],q['PosX'],q['PosY'],q['Rot'],'Bottom'])
    print('righe',n,'pezzi',sum(map(len,g.values())),'nel pos ma non in bom',set(P)-inb)
nc=collections.defaultdict(list)
for r,(v,fp,c) in D.items():
    for p,x in c.items(): nc[x].append(f'{r}.{p}')
with open('out/kicad/Collegamenti.csv','w',newline='') as f:
    o=csv.writer(f);o.writerow(['Rete','Piedini'])
    for k in sorted(nc): o.writerow([k,' '.join(nc[k])])
L=json.load(open('dati.json'))['lcd']
with open('out/kicad/Mappa_contatti_LCD.csv','w',newline='') as f:
    o=csv.writer(f);o.writerow(['Contatto LCD','Pin HT16C24A','Uscita'])
    for k,(p,s) in L.items(): o.writerow([k,p,s])
single=[k for k,v in nc.items() if len(v)<2];print('reti con un solo piedino:',single)
