from pathlib import Path
import hashlib,json
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parent
passed=[];errors=[];network=[];captures=[]
def check(ok,label):
 if not ok:raise AssertionError(label)
 passed.append(label)
with sync_playwright() as p:
 browser=p.firefox.launch(headless=True,executable_path='/tmp/hidden-ways-tools/browsers/firefox-1538/firefox/firefox')
 context=browser.new_context(viewport={'width':1100,'height':900},offline=True,accept_downloads=True)
 page=context.new_page();page.on('pageerror',lambda e:errors.append(str(e)));page.on('request',lambda r:network.append(r.url) if r.url.startswith(('http:','https:')) else None)
 page.goto((ROOT/'web/index.html').as_uri());page.wait_for_function("document.documentElement.dataset.ready==='true'",timeout=30000)
 page.add_style_tag(content='#game { width:320px !important; height:240px !important; max-width:none !important; }')
 def value(name):return page.evaluate('window.wanderTest.module._wander_'+name+'()')
 def screen(n):page.wait_for_function('window.wanderTest.module._wander_screen()==='+str(n),timeout=3000)
 def click(x,y):
  canvas=page.locator('#game');canvas.scroll_into_view_if_needed();b=canvas.bounding_box();page.mouse.click(b['x']+x*b['width']/320,b['y']+y*b['height']/240)
 def capture(name):
  page.wait_for_timeout(60);page.locator('#game').screenshot(path=str(ROOT/(name+'.png')))
  captures.append({'file':name+'.png','region':value('region'),'edge':value('route_edge'),'x_q8':value('x'),'lane_q8':value('lane'),'screen':value('screen')})
 page.on('dialog',lambda d:d.accept())
 page.locator('#save-file').set_input_files(str(ROOT/'far-complete-v2.wander'))
 page.wait_for_function("document.getElementById('save-status').textContent==='JOURNAL RESTORED'",timeout=5000)
 check(value('far_complete')==1 and value('complete')==1 and value('hidden_started')==0,'Actual v2 import retains both earlier endings and leaves Hidden Ways optional')
 page.locator('#game').focus();page.keyboard.press('Enter');screen(1)
 page.keyboard.press('m');screen(3);check(value('atlas_page')==1,'Completed Far save opens its actual atlas page')
 capture('far-atlas')
 click(256,176);screen(3);check(value('atlas_page')==2,'Pointer selects the third atlas')
 capture('hidden-atlas-before-start')
 click(185,221);screen(6);capture('hidden-introduction');page.keyboard.press('Enter');screen(1)
 check(value('region')==10 and value('hidden_started')==1,'Normal atlas control begins the third expedition without replay')
 capture('meridian-entry')
 page.keyboard.press('l');screen(11);capture('meridian-local-map')
 stationary=value('x');page.wait_for_timeout(150);check(value('x')==stationary,'The local map stops movement')
 page.keyboard.press('l');screen(1)
 # Actual DOM keyboard events drive the compiled core. Only clock updates are
 # accelerated; no position or progress field is assigned by the review.
 page.keyboard.down('w')
 page.evaluate('for(let i=0;i<36;i++)window.wanderTest.module._wander_tick(17)')
 page.keyboard.up('w')
 page.wait_for_timeout(50)
 check(value('x')>6144,'Browser keyboard moves the graph camera')
 capture('meridian-approach')
 # Replay to the fork using public held keys and read-only position metadata.
 page.keyboard.down('w')
 page.evaluate('for(let i=0;i<1200 && window.wanderTest.module._wander_x()<34*256;i++)window.wanderTest.module._wander_tick(17)')
 page.keyboard.up('w');capture('meridian-fork-sign')
 page.keyboard.down('w');page.keyboard.down('a')
 page.evaluate('for(let i=0;i<700 && window.wanderTest.module._wander_route_edge()===0;i++)window.wanderTest.module._wander_tick(17)')
 page.keyboard.up('a');page.keyboard.up('w')
 check(value('route_edge')==1,'Ordinary browser left steering selects the upper physical branch')
 capture('meridian-upper-fork')
 page.keyboard.press('l');screen(11);capture('meridian-local-map-after-fork')
 page.keyboard.press('Escape');screen(1)
 # A held input must not leak through focus loss or the map.
 page.keyboard.down('w');page.evaluate("window.dispatchEvent(new Event('blur'))");page.keyboard.up('w');screen(2)
 stopped=value('x');page.evaluate('for(let i=0;i<30;i++)window.wanderTest.module._wander_tick(17)')
 check(value('x')==stopped,'Browser blur stops the graph camera and clears held input')
 page.keyboard.press('Escape');screen(1)
 page.keyboard.press('l');screen(11);page.set_viewport_size({'width':390,'height':844})
 check(page.evaluate('document.documentElement.scrollWidth<=innerWidth+1'),'Narrow browser layout has no horizontal overflow')
 capture('narrow-local-map')
 with page.expect_download() as dl:page.locator('#export-save').click()
 dl.value.save_as(ROOT/'hidden-current-v3.wander')
 check((ROOT/'hidden-current-v3.wander').stat().st_size==176,'Actual browser download writes a complete v3 journal')
 check(not errors and not network,'All interim review flows have zero page errors and runtime network requests')
 receipt=json.loads((ROOT/'web/build-receipt.json').read_text())
 report={'kind':'independent-interim-browser-upgrade-and-route-review','browser':'Firefox','version':browser.version,'source_commit':'383b7c69fe14c115cfce973fbf4e2a3efdffc503','source_tree':'367ec07e724ed85fb725a6cd2df6ce1b674de01b','build_input_fingerprint':receipt['input_fingerprint'],'offline_file_url':True,'native_capture_css':'canvas width320px height240px','imported_fixture_producer':'3254d833604b06a920aeffe15b0194da48108d91','fixture_sha256':hashlib.sha256((ROOT/'far-complete-v2.wander').read_bytes()).hexdigest(),'input':'DOM pointer/keyboard; accelerated fixed-step clock only','complete_three_journey_playthrough':False,'checks':passed,'captures':captures,'page_errors':errors,'network_requests':network,'physical_device_tested':False,'files':{p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in ROOT.iterdir() if p.suffix in ('.png','.wander','.py')}}
 (ROOT/'report.json').write_text(json.dumps(report,indent=2)+'\n')
 print('PASS independent Firefox interim review:',len(passed),'checks;',len(captures),'actual native-size captures; no errors/network')
 context.close();browser.close()
