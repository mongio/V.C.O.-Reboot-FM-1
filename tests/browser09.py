from playwright.sync_api import sync_playwright
from pathlib import Path
with sync_playwright() as pp:
 b=pp.chromium.launch(executable_path=__import__('os').environ.get('CHROMIUM','/tmp/chromium'),args=['--no-sandbox','--disable-gpu','--disable-dev-shm-usage'])
 p=b.new_page(viewport=dict(width=1344,height=860));p.set_default_timeout(3200);err=[]
 p.on('pageerror',lambda e:err.append(str(e)))
 url=next(Path('dist').glob('*0_9_Editor.html')).resolve().as_uri()
 p.goto(url);p.wait_for_timeout(450)
 print(err,p.title(),p.locator('#sp').is_visible(),flush=True)
 p.screenshot(path='panel.png')
 p.click('#spPlay');p.wait_for_timeout(650);print(p.evaluate('[running(),peak,val(4,20),val(4,21),val(4,35)]'))
 p.click('#spB');p.click('#spStyles [data-style="9"]');p.click('#spChords button');p.wait_for_timeout(450)
 print(p.evaluate('[running(),peak,val(4,47),held.size]'))
 p.click('#spPanic');assert p.evaluate('!running()&&held.size===0')
 p.click('#spA');p.click('#spEditTitle')
 p.click('#spRoll button')
 assert p.evaluate("matrixDirty&&x.sp_mask(4,0,-1)===(originalBank[3][0]^1)")
 with p.expect_download() as ev:p.click('#spExport')
 ev.value.save_as('bank-test.json')
 p.click('#spReset')
 assert p.evaluate("x.sp_mask(4,0,-1)===originalBank[3][0]")
 p.locator('#spImport').set_input_files('bank-test.json');p.wait_for_timeout(150)
 assert p.evaluate("x.sp_mask(4,0,-1)===(originalBank[3][0]^1)")
 p.click('#spReset')
 p.select_option('#spProfile','0'); assert p.evaluate('val(4,39)===0')
 p.select_option('#spProfile','1')
 for j in range(1,16):
  p.click(f'#spStyles [data-style="{j}"]')
  assert p.evaluate("document.querySelectorAll('#spRoll button').length===12*stepCount(val(4,20))")
 p.select_option('#factory','4');p.click('#applyPreset');p.click('#spChords button')
 p.wait_for_timeout(350);print('Solo',p.evaluate('[val(4,20),val(4,35),peak]'));assert p.evaluate('peak>0')
 p.click('#spPanic')
 p.set_viewport_size(dict(width=390,height=844));print('mobile width',p.evaluate('document.documentElement.scrollWidth'))
 p.goto(url+'?install=1');p.wait_for_timeout(250);print('installer',p.locator('h1').first.inner_text(),err);assert not err
