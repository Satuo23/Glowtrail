"""Stage the same game data for the browser. Keep the original PNGs in the UE package."""
from pathlib import Path as P
import re, json, base64, sys, shutil, subprocess
from concurrent.futures import ThreadPoolExecutor
images=re.findall('"([^"]+png)"',P('Source/Glowtrail/Art.inl').read_text())
def inline(file):return base64.b64encode(P(file).read_bytes()).decode()
dist='--offline' in sys.argv
art=P('Content/Trail')
preview=P('Preview')
def image(name):
    original=art/name
    path=preview/name
    if shutil.which('convert') and original.stat().st_size>299999:
        path=path.with_suffix('.webp')
        if not path.exists() or original.stat().st_mtime>path.stat().st_mtime:
            subprocess.run(['convert',original,'-quality','91',path],check=True)
    elif not dist:
        shutil.copyfile(original,path)
    else:
        path=original
    if not dist:return path.name
    return 'data:image/'+path.suffix[1:]+';base64,'+inline(path)
with ThreadPoolExecutor(3) as pool:
    urls=list(pool.map(image,images))
src=P('Tools/player.html').read_text()
src=src.replace('@WASM@',('data:application/wasm;base64,'+inline('Preview/game.wasm')) if dist else 'game.wasm')
src=src.replace('@FILES@',json.dumps(urls))
src=src.replace('@SOUND@','data:application/octet-stream;base64,'+inline(art/'sounds.bin') if dist else 'sounds.bin')
if not dist:
    for i in ['sounds.bin','Fredoka-OFL.txt','Fluent-MIT.txt']:
        shutil.copyfile(art/i,preview/i)
else:
    src=src.replace('</body>','<!--\n'+'\n'.join(f.read_text() for f in sorted(art.glob('*.txt')))+'\n-->\n</body>')
P('../Glowtrail.html' if dist else 'Preview/index.html').write_text(src)
