from pathlib import Path
import re, subprocess, zipfile
base=Path('../work')
vco=base/'vco'
funcs=re.findall(r'^(?:void|int|int32_t|Studio)\s+\*?(\w+)\(',Path('bridge.c').read_text(),re.M)
funcs+=['factory_apply','ddm_hit','vco_silence','vco_play','vco_note','vco_release','vco_hit','vco_bend','vco_wheel','vco_pressure','vco_frequency','vco_esp_gate','ar_position','ar_current','vco_running','vco_position','vco_partner_lamp','sp_mask','sp_head','vco_delay_ms','vco_delay_limit']
cmd=[str(Path(__import__('ziglang').__file__).parent/'zig'),'cc','-target','wasm32-freestanding','-O2','-g0','-ffp-contract=off','-fno-sanitize=all','-nostdlib','-DPLAT_HOST',*([] if any('personal' in a for a in __import__('sys').argv[1:]) else ['-DDDM_NO_PRIVATE']),'-I','../work/base/include','-I','../work/vco','../work/vco/engine.c','bridge.c','-Wl,--no-entry','-Wl,--export-memory',*['-Wl,--export='+f for f in funcs],'-o','core.wasm']
subprocess.run(cmd,check=True)
