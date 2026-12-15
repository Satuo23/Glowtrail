"""Go from the first egg to a hatched pet using the actual tap targets and keyboard."""
from pathlib import Path
import os, shutil, sys
from playwright.sync_api import sync_playwright

url=sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:3000/'
folder=Path(os.environ.get('CAPTURES','/tmp'))
folder.mkdir(exist_ok=True,parents=True)
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=shutil.which('chromium'),args=['--no-sandbox'])
    p=b.new_page(viewport={'width':1440,'height':810},has_touch=True)
    errors=[]
    p.on('pageerror',lambda msg: errors.append(str(msg)))
    p.on('response',lambda r:errors.append(r.url[:127]) if not r.ok and r.status!=304 else None)
    p.add_init_script('''window.heard=[];
    const original=AudioBufferSourceNode.prototype.start;
    AudioBufferSourceNode.prototype.start=function(...args){
      window.heard.push(this.buffer.duration);return original.apply(this,args);
    }''')
    def loaded():
        p.wait_for_selector('main',state='detached',timeout=50000)
        p.wait_for_timeout(280)
    def snap(n,delay=200):
        p.wait_for_timeout(delay)
        p.screenshot(path=str(folder/(n+'.png')))
    def tap(x,y):
        p.touchscreen.tap(x,y)
    def key(k):
        p.keyboard.press(k)
        p.wait_for_timeout(185)
    def check(idx,n):
        p.wait_for_function('''([i,n])=>{
            const v=localStorage.getItem('glowtrail.7');
            return v && new Int32Array(Uint8Array.from(atob(v),x=>x.charCodeAt(0)).buffer)[i]===n;
        }''',arg=[idx,n],timeout=7000)
    p.goto(url,timeout=60000)
    loaded()
    snap('clearing')
    tap(569,240)
    snap('gliding')
    p.set_viewport_size({'width':390,'height':844})
    snap('portraitflight')
    tap(195,80)
    tap(104,281)
    check(303,1)
    assert p.evaluate('heard.some(d=>d>.5 && d<3.5)')
    p.reload(timeout=60000)
    loaded()
    check(303,1)
    key('f')
    tap(284,464)
    check(303,2)
    tap(125,635)
    check(297,1)
    check(310,1)
    snap('firstword')
    key('f')
    p.set_viewport_size({'width':1440,'height':810})
    key('k')
    snap('market')
    tap(394,311)
    check(311,1)
    key('Escape')
    key('n')
    snap('newnest')
    key('Escape')
    key('h')
    snap('litroom')
    key('h')
    key('f')
    snap('cat')
    for i,centers in enumerate([[(460,551),(1145,518),(777,283)],[(460,551),(777,283),(1145,518)]]):
        for j,(x,y) in enumerate(centers):
            tap(x,y)
            check(303 if j<2 else 297,j+1 if j<2 else i+2)
        if i==0:
            key('f')
            key('f')
    check(309,1)
    snap('hatch',4900)
    key('f')
    snap('flyingbuddy')
    key('e')
    snap('buddyguide')
    key('n')
    snap('family')
    key('n')
    key('Shift')
    p.wait_for_timeout(630)
    key('h')
    p.reload(timeout=60000)
    loaded()
    check(295,2)
    check(311,1)
    check(297,3)
    check(309,1)
    snap('buddyroom')
    assert not errors,errors
    print('Passed. Egg, flight, audio, touch steering, partial reload, hatch, companion, market, dash and home.')
    b.close()
