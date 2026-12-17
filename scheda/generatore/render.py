import pcbnew,re,cairosvg
from gerbonara import LayerStack
st=LayerStack.open('gz')
b=pcbnew.LoadBoard('TigerClock.kicad_pcb');W,H=57.8667,62.0667
def base(side):
    s=str(st.to_pretty_svg(side=side));vb=[float(x) for x in re.search(r'viewBox="([^"]+)"',s)[1].split()]
    open(f'base_{side}.svg','w').write(s);cairosvg.svg2png(bytestring=s.encode(),write_to=f'base_{side}.png',output_width=1800);print(side,vb)
for s in('top','bottom'): base(s)
