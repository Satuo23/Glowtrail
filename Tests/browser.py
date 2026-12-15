"""Play the first trail with real pointer, audio and key events in Chromium."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import sys, os, shutil
url=sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:3000/'
images=Path(os.environ.get('CAPTURES','/tmp'))
errors=[]
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=shutil.which('chromium'),args=['--no-sandbox'])
    page=b.new_page(viewport={'width':1440,'height':810},has_touch=True)
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('response',lambda r:errors.append((r.status,r.url[:160])) if r.status>=400 else None)
    page.add_init_script('''window.heard=[];
    const audioStart=AudioBufferSourceNode.prototype.start;
    AudioBufferSourceNode.prototype.start=function(...args){
      window.heard.push(this.buffer.duration);return audioStart.apply(this,args);
    }''')
    def snap(name):
        page.wait_for_timeout(160)
        page.screenshot(path=str(images/(name+'.png')))
    def wait_for_save(i,n):
        page.wait_for_function("""([i,n])=>{
            const saved=localStorage.getItem("glowtrail.7");
            if (!saved) return false;
            const bytes=Uint8Array.from(atob(saved),x=>x.charCodeAt(0));
            return new Int32Array(bytes.buffer)[i]===n
        }""",arg=[i,n],timeout=15000)
    page.goto(url,timeout=60000)
    page.wait_for_selector('main',state='detached',timeout=40000)
    wait_for_save(2,0)
    snap('start')
    page.keyboard.press('r')
    page.wait_for_timeout(180)
    page.mouse.click(436,201)
    page.wait_for_timeout(250)
    assert page.evaluate('heard.some(v=>v>1 && v<2.5)')
    page.mouse.click(534,572)
    page.wait_for_timeout(300)
    wait_for_save(2,0)
    page.touchscreen.tap(878,546)
    wait_for_save(2,1)
    snap('step2')
    page.keyboard.press('3')
    wait_for_save(2,2)
    page.keyboard.press('3')
    wait_for_save(2,3)
    snap('order')
    page.keyboard.press('3')
    page.wait_for_timeout(1300)
    page.keyboard.press('1')
    page.wait_for_timeout(1300)
    page.keyboard.press('2')
    wait_for_save(2,4)
    page.keyboard.press('1')
    wait_for_save(2,5)
    wait_for_save(13,1)
    snap('gift')
    page.reload(timeout=60000)
    page.wait_for_selector('main',state='detached',timeout=40000)
    page.wait_for_timeout(240)
    page.keyboard.press('2')
    wait_for_save(8,2)
    wait_for_save(13,0)
    snap('snow')
    page.keyboard.press('p')
    snap('menu')
    page.keyboard.press('p')
    page.keyboard.press('t')
    page.wait_for_timeout(260)
    page.keyboard.press('2')
    page.keyboard.press(' ')
    page.wait_for_timeout(2340)
    snap('carries')
    page.keyboard.press('Escape')
    page.set_viewport_size({'width':390,'height':844})
    snap('phone')
    page.touchscreen.tap(45,29)
    snap('phonemap')
    page.touchscreen.tap(277,321)
    wait_for_save(1,1)
    snap('bloom')
    assert not errors, errors
    print('Passed. Narration, retry, touch jump, sentences, spell, reload, story maker, phone map.')
    b.close()
