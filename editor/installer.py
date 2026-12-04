from pathlib import Path
import base64, json,re,hashlib
def installer(base,fw):
    web=base/'web'; raw=fw.read_bytes();product=''.join(chr((m-i-1)&255) for i in range(20) if (m:=raw[i*48+47])!=125)
    assert product=='FM-1_749000600', product   # 0.6: a new identity for each version
    parts=[]
    for f in ('fm1ports.js','fm1pkg.js','fm1ota.js'):
        s=(web/f).read_text();s=re.sub(r'^export\s+','',s,flags=re.M);s=re.sub(r'^import .*?;\n','',s,flags=re.M);parts.append(s)
    s=(web/'installer.html').read_text().replace('/*LIB*/','\n'.join(parts)).replace('/*APP*/','null')
    for key,value in {'NAME':'V.C.O. Reboot','RES':'resources','RES_JA':'resources','REPO':'https://github.com/jvitkauskas/m-flasher','REPO_SHORT':'M-Flasher','LICENSE':'MPL-2.0','CREDITS':''}.items():s=s.replace('{{'+key+'}}',value)
    encoded=base64.b64encode(raw).decode()
    meta=dict(product=product,version='0.6 TEST',backup=True,boot=None,res=None,pkg='data:application/octet-stream;base64,'+encoded)
    s=s.replace('/*META*/',json.dumps(meta)).replace('if (productOf(pkg) !== meta.product)',f'if (await sha256hex(pkg) !== "{hashlib.sha256(raw).hexdigest()}" || productOf(pkg) !== meta.product)')
    s=s.replace('href="../backup/"','href="https://github.com/jvitkauskas/m-flasher"').replace('Back up VCO Studio','M-Flasher · full backup').replace('href="../" data-t="manual"','href="?" data-t="manual"')
    s=s.replace('no warranty. Source:', 'no warranty. Backup and recovery:').replace('href="https://github.com/jvitkauskas/m-flasher" target="_blank" rel="noopener">M-Flasher', 'href="https://github.com/jvitkauskas/m-flasher" target="_blank" rel="noopener">M-Flasher')
    s=s.replace('<h1>Install VCO Studio</h1>','<h1>V.C.O. Reboot 0.6 · FM-1</h1><p>Collega il tuo FM-1 con un cavo USB dati. Premi <b>Install</b> e autorizza MIDI SysEx. Resta su questa pagina e attendi <b>Done</b> prima di scollegare lo strumento.</p>')
    return s
