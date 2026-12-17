# Unisce modello, hw.js, firmware compilato e pagina web vera in pub/ (da lanciare dopo compila.sh)
import os, shutil
m = open('modello.html').read(); hw = open('hw.js').read(); hw = hw[:hw.index("if (typeof module")]
for a, b in (("@METEO@", "La sveglia rilegge il meteo ogni 15 minuti con il cavo, ogni 12 ore a pile. Usa “Avanti 1 ora” per vederlo cambiare."), ("@HW@", hw)):
    assert a in m; m = m.replace(a, b)
os.makedirs('pub', exist_ok=True); open('pub/index.html', 'w').write(m); shutil.copy('scheda.js', 'pub/'); p = open('../firmware/include/pagina.h').read(); p = p[p.index('R"HTML(') + 7:p.rindex(')HTML"')]
open('pub/sveglia.html', 'w').write(p.replace('<head>', '<head>' + open('ponte.html').read(), 1))
