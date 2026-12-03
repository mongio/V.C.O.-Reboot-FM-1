from pathlib import Path
from installer import installer
import base64, json, zipfile,io,ctypes as C, subprocess
P=Path(__file__).resolve().parent
v=P.parent/'work/vco'
app=(v/'app.c').read_text()
fmt=app[app.index('static const char *knob_value('):app.index('#include "instrument_ui.inc"')].replace('static const char *knob_value','const char *knob_value')
(P/'metadata.c').write_text('#include "engine.h"\n#include <stdio.h>\nvoid number(int v,char *s){sprintf(s,"%d",v);}\n'+fmt)
subprocess.run(['gcc','-fPIC','-shared','-O2','-DPLAT_HOST','-I'+str(v),'-I'+str(P.parent/'work/base/include'),str(v/'engine.c'),str(P/'metadata.c'),'-o',str(P/'metadata.so')],check=True)
d=C.CDLL(str(P/'metadata.so'))
class Knob(C.Structure):_fields_=[('label',C.c_char_p),('max',C.c_uint8),('initial',C.c_uint8)]
class Page(C.Structure):_fields_=[('title',C.c_char_p),('knobs',Knob*4)]
d.knob_value.restype=C.c_char_p
pan=(C.POINTER(Page)*10).in_dll(d,'panels');pages=(C.c_uint8*10).in_dll(d,'pages')
panels=[]
for m,p in enumerate(pan):
 row=[]
 for j in range(pages[m]):
  pg=p[j];knobs=[]
  for k,key in enumerate(pg.knobs):
   if not key.label:knobs.append(None);continue
   labels=[d.knob_value(m,4*j+k,z,C.create_string_buffer(64)).decode() for z in range(key.max+1)]
   choices=any(not s.lstrip('-').isdigit() for s in labels)
   knobs.append(dict(name=key.label.decode(),max=key.max,labels=labels if labels!=list(map(str,range(key.max+1))) else None,options=choices))
  row.append(dict(name=pg.title.decode(),knobs=knobs))
 panels.append(row)
b64=lambda b:base64.b64encode(b).decode()
models=[['Korg','MS-20','Sintetizzatore monofonico · revisione late / OTA'],['Roland','SH-101','Sintetizzatore monofonico · VCO, sub e arpeggiatore'],['Boss','DR-110','Dr. Rhythm Graphic · sei voci e accento'],['Sound Master','SR-88','Memory Rhythm · quattro voci'],['Farfisa','PR-110R','Professional · organo a due manuali e Bravissimo'],['Farfisa','Soundmaker','Strings, sezione polifonica e sintetizzatore monofonico'],['DOD','680 Analog Delay','Delay analogico · circuito stock e modifica VCO'],['Laboratorio','Molla','Riverbero artigianale · due percorsi di dispersione'],['Ibanez','CS9','Stereo Chorus · velocità e profondità'],['Ibanez','PT9','Phaser · velocità, profondità e feedback']]
credits=[['Foto del modello · Soundgas','https://soundgas.com/products/korg-ms-20'],['Foto · Soundgas','https://soundgas.com/products/roland-sh-101-279013'],['Foto · Polynominal','https://www.polynominal.com/site/studio/gear/sold/Boss_dr110/index.html'],['Foto · Soundgas','https://soundgas.com/products/sound-master-memory-rhythm-sr-88-boxed'],['Foto d’archivio · Tasten Welt, maggio–giugno 1980, p. 41','https://www.analogorgel.de/data/Combo-Orgeln_komplett.pdf#page=5'],['Foto · Polynominal','https://www.polynominal.com/farfisa-soundmaker/'],['Foto del modello di serie · Alto Music','https://www.altomusic.com/products/dod-680-analog-delay'],['Disegno di una vaschetta generica · VCO Studio',''],['Foto · Tonehome','https://www.tonehome.de/ibanez/9-series/cs9-stereo-chorus/'],['Foto · Tonehome','https://www.tonehome.de/ibanez/9-series/pt9-phaser/']]
imgs = ['data:image/webp;base64,' + b64((P / 'assets' / f'{i}.webp').read_bytes()) for i in range(len(models))]
b=io.BytesIO()
with zipfile.ZipFile(b,'w',zipfile.ZIP_DEFLATED) as z:
 for name in ['factory.inc','superpartner.inc','bbd.inc','engine.c','engine.h','arranger.h','arranger.inc','rhythm.inc','pedals.inc','strings.inc','panels.h','LICENSE']:z.write(v/name,'vco/'+name)
 for name in ['plat.h','plat_uid.h','fastmath.h']:z.write(P.parent/'work/base/include'/name,'include/'+name)
 z.write(P/'bridge.c','bridge.c')
 for f in ['app.c','app.h','instrument_ui.inc','arranger_ui.inc','frontpanels.h','fm1.toml','words.tsv']:z.write(v/f,'vco/'+f)
 for f in ['LICENSE','NOTICE']:z.write(P.parent/'work/base'/f,'fm1-base/'+f)
 for f in ['fm1ota.js','fm1pkg.js','fm1ports.js','installer.html']:z.write(P.parent/'work/base/web'/f,'fm1-base/web/'+f)
 z.write(P/'installer.py','installer.py')
d.factory_name.restype=C.c_char_p
presets=[[d.factory_name(bank,i).decode() for i in range(d.factory_count(bank))] for bank in range(11)]
js=(P/'app.js').read_text()
package=P.parent/'dist/VCO_Reboot_FM1_0_5_TEST.fwsc'
package.write_bytes((v/'build/vco-studio.fwsc').read_bytes())
install_html=installer(P.parent/'work/base',package)
payload=dict(presets=presets,installer=b64(install_html.encode()),models=models,credits=credits,images=imgs,wasm=b64((P/'core.wasm').read_bytes()),panels=panels,source=b64(b.getvalue()))
h=(P/'layout.html').read_text().replace('__DATA__',json.dumps(payload,separators=(',',':'))).replace('__JS__',js)
out=P.parent/'dist/VCO_Reboot_FM1_0_5_Editor.html'
out.write_text(h);print(out,out.stat().st_size)
