"""Exercise direct movement, a delivery, furniture, a hat, a flower and a lock."""
import os, shutil, sys
from pathlib import Path
from playwright.sync_api import sync_playwright
folder=Path(os.environ.get('CAPTURES','/tmp'))
url=sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:3000/'
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=shutil.which('chromium'),args=['--no-sandbox'])
    p=b.new_page(viewport={'width':1440,'height':810},has_touch=True)
    errors=[]
    p.on('pageerror',lambda msg:errors.append(str(msg)))
    p.on('response',lambda r:errors.append(r.url[:100]) if not r.ok and r.status!=304 else None)
    def show(n,delay=130):
        p.wait_for_timeout(delay);p.screenshot(path=str(folder/(n+'.png')))
    def click(x,y,delay=140):
        p.touchscreen.tap(x,y);p.wait_for_timeout(delay)
    def wait_state(i,v):
        p.wait_for_function('''([i,n])=>{
            const s=localStorage.getItem("glowtrail.7");
            return s && new Int32Array(Uint8Array.from(atob(s),x=>x.charCodeAt(0)).buffer)[i]===n
        }''',arg=[i,v],timeout=8000)
    def loaded():
        p.wait_for_selector('main',state='detached',timeout=50000)
        p.wait_for_timeout(200)
    p.goto(url,timeout=60000);loaded();wait_state(2,0)
    show('field')
    click(390,615)
    wait_state(262,1);wait_state(280,1)
    show('hat')
    click(1325,270)
    wait_state(268,1);wait_state(282,1);wait_state(281,3)
    show('friend')
    click(1075,62);wait_state(295,2)
    click(298,539);click(468,383);wait_state(286,0)
    click(1112,63);click(504,414);wait_state(283,1)
    show('outfit')
    click(1216,112)
    click(864,65);show('plant')
    click(1035,735);wait_state(16,208)
    p.reload(timeout=60000);loaded()
    wait_state(283,1);wait_state(286,0);wait_state(16,208)
    show('cottage')
    p.set_viewport_size({'width':390,'height':844});show('cottage_phone')
    click(341,75);wait_state(295,0)
    p.set_viewport_size({'width':1440,'height':810})
    show('beforelock',240)
    click(1067,190,1670);show('chest')
    p.keyboard.press('2');p.keyboard.press('3');p.keyboard.press('1')
    wait_state(274,1);wait_state(280,4)
    p.keyboard.press('Escape');p.wait_for_timeout(180)
    p.keyboard.down('ArrowRight')
    wait_state(1,1)
    p.keyboard.up('ArrowRight')
    show('newarea',560)
    p.keyboard.press('m');show('map')
    assert not errors,errors
    print('Passed. Taps, walking, delivery, closet and companion, rearranging a room, garden pin, persistence, phone, chest, travel.')
    b.close()
