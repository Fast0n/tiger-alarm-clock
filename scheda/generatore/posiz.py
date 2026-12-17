add('U7','Package_TO_SOT_SMD','SOT-23-6','USBLC6-2SC6',12.4,19.2,90,{'1':'USB_DP','2':'GND','3':'USB_DM','4':'USB_DM','5':'VBUS','6':'USB_DP'})
R('R1','5.1k',10.8,15.4,0,'CC1','GND');R('R2','5.1k',10.8,23.3,0,'CC2','GND')
# alimentazione: due diodi Schottky, USB e pile non si toccano mai
C('C1','10uF',15.0,23.6,0,'VBUS',s='0805_2012')
add('D1','Diode_SMD','D_SMA','SS34',24.6,25.0,0,{'1':'VSYS','2':'VBUS'})
add('D5','Diode_SMD','D_SMA','SS34',19.6,33.2,180,{'1':'VSYS','2':'BAT+'})
R('R9','100k',24.3,28.0,0,'VBUS','USB_SENSE');R('R30','150k',19.0,23.4,0,'USB_SENSE','GND')
C('C15','100uF',19.6,29.2,0,'VSYS',s='1210_3225')
C('C4','22uF',25.0,30.2,0,'VSYS',s='0805_2012')
add('U5','Package_TO_SOT_SMD','SOT-23-5','TLV75533PDBVR',29.2,31.0,0,{'1':'VSYS','2':'GND','3':'VSYS','5':'+3V3'})
C('C5','22uF',29.4,27.8,0,'+3V3',s='0805_2012')
# ESP32-S3
M={'1':'GND','2':'+3V3','3':'EN','40':'GND','41':'GND','13':'USB_DM','14':'USB_DP','27':'BOOT',
 '17':'SDA','18':'SCL','4':'LCD_EN','9':'BL_PWM','10':'BZ_PWM','12':'VBAT_ADC','7':'NTC','6':'NTC_P','11':'USB_SENSE',
 '19':'G1','20':'G2','21':'G3','22':'G4','23':'G5','38':'G6','24':'G7','39':'G8'}
add('U1','RF_Module','ESP32-S3-WROOM-1','ESP32-S3-WROOM-1-N8',45.0,22.9,90,M)
C('C6','22uF',35.5,34.2,0,'+3V3',s='0805_2012');C('C7','100nF',52.0,33.6,180,'+3V3')
R('R10','10k',34.8,38.0,0,'+3V3','EN');C('C8','1uF',34.8,39.8,0,'EN')
add('SW2','Button_Switch_SMD','SW_SPST_B3U-1000P','RESET',42.6,4.0,0,{'1':'EN','2':'GND'})
add('SW3','Button_Switch_SMD','SW_SPST_B3U-1000P','BOOT',47.4,4.0,0,{'1':'BOOT','2':'GND'})
for i,(nm,x,y) in enumerate([('P1_1',12,0),('P1_2',0,0),('P1_3',0,0),('P1_4',0,0),('SW1_A',0,0),('TOP_1',0,0),('TOP_2',0,0),('TOP_3',0,0)]):
    R(f'R{11+i}','330',19.95+1.55*i,14.2,90,nm,f'G{i+1}')
R('R19','470k',28.0,42.8,90,'BAT+','VBAT_ADC');R('R20','470k',29.5,42.8,90,'VBAT_ADC','GND');C('C9','100nF',31.0,42.8,90,'VBAT_ADC')
R('R21','10k',22.6,2.6,90,'NTC_P','NTC')
add('TH1','Resistor_SMD','R_0603_1608Metric','NTC 10k B3950',24.2,2.6,90,{'1':'NTC','2':'GND'})
# driver LCD
H={'1':'+3V3','2':'SDA','3':'SCL','4':'GND','80':'VLCD'}
for i in range(8): H[str(5+i)]=f'COM{i}'
for n,(pin,seg) in LCDMAP.items(): H[str(pin)]=seg
_u2=add('U2','Package_QFP','LQFP-80_10x10mm_P0.4mm','HT16C24A-80LQFP',45.3,40.9,0,H)
C('C10','100nF',36.6,45.4,90,'+3V3')
R('R22','4.7k',34.6,42.4,90,'+3V3','SDA');R('R23','4.7k',33.0,42.4,90,'+3V3','SCL')
for i in range(8):
    x=20.9+1.6*i;custom(f'C{i}_','Presa COM',x,47.6,[('1','th',x,47.6,1.1,1.1,.6,f'COM{i}')])
    text(f'C{i}',x,46.3,.7)
add('U6','Package_TO_SOT_SMD','SOT-23-6','REG71050DDCR',55.5,36.4,90,{'1':'V5LCD','2':'GND','3':'LCD_EN','4':'CP-','5':'VSYS','6':'CP+'})
C('C11','220nF',55.4,33.6,0,'CP+','CP-')
C('C12','2.2uF',55.5,39.2,0,'VSYS');C('C13','2.2uF',55.5,40.8,0,'V5LCD')
add('RV1','Potentiometer_SMD','Potentiometer_Bourns_TC33X_Vertical','TC33X-2-104E 100k',55.2,44.0,0,{'1':'V5LCD','2':'VLCD','3':'GND'})
C('C14','100nF',36.4,48.4,0,'VLCD')
R('R24','100k',35.4,36.2,0,'LCD_EN','GND')
add('Q4','Package_TO_SOT_SMD','SOT-23','AO3400A',13.4,28.0,0,{'1':'Q4_G','2':'GND','3':'Q4_D'})
R('R25','56',12.6,31.2,0,'Q4_D','LED_K');R('R26','100',16.0,26.0,0,'BL_PWM','Q4_G');R('R27','100k',10.2,33.0+3,90,'Q4_G','GND')

add('Q5','Package_TO_SOT_SMD','SOT-23','AO3400A',13.6,36.8,0,{'1':'Q5_G','2':'GND','3':'BZ_K'})
R('R28','100',17.4,36.6,90,'BZ_PWM','Q5_G');R('R29','100k',19.0,36.6,90,'Q5_G','GND')
add('D2','Diode_SMD','D_SOD-123','1N4148W',2.6,54.6,90,{'1':'VSYS','2':'BZ_K'})

for p in _u2.Pads():
    z=p.GetSize();p.SetSize(pcbnew.VECTOR2I(max(z.x,z.y),mm(.2)) if z.x>z.y else pcbnew.VECTOR2I(mm(.2),z.y)) 
