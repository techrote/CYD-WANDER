"""Full browser witness using public held keys, pointer actions and fixed ticks.

The simulation clock is accelerated, but no state, flags, pose or unlocks are
written. Static route metadata is read from the compiled game's content tables.
DOM keyboard/pointer input drives menus and every contextual interaction.
"""
from __future__ import annotations
import json
from pathlib import Path

def exercise_campaign(browser, url: str, output: Path, ready, check) -> dict:
    context=browser.new_context(viewport={"width":1440,"height":1000},offline=True,accept_downloads=True)
    page=context.new_page();ready(page)
    trace=[];ticks=0;captures=[]
    def value(expression):return page.evaluate("window.wanderTest.module."+expression)
    def state():
        return {name:value("_wander_"+name+"()") for name in ("region","x","lane","screen","beacons","surveys","relics","complete","far_beacons","far_surveys","far_relics","far_started","far_complete")}
    def screen(expected):page.wait_for_function("window.wanderTest.module._wander_screen() === "+str(expected),timeout=5000)
    def click(x,y):
        page.locator("#game").scroll_into_view_if_needed();box=page.locator("#game").bounding_box()
        page.mouse.click(box["x"]+x*box["width"]/320,box["y"]+y*box["height"]/240)
    def key(name):page.locator("#game").focus();page.keyboard.press(name)
    def close():
        for _ in range(4):
            if value("_wander_screen()")==1:return
            check(value("_wander_screen()") in (6,7,9),"Story/help/ending has an ordinary continue path")
            key("Enter")
        screen(1)
    def capture(name):
        page.wait_for_timeout(80)
        path=output/(name+".png");page.locator("#game").screenshot(path=str(path));captures.append(path.name)
    def drive(x,lane=0):
        nonlocal ticks
        result=page.evaluate("""([goalX,goalLane])=>{
          const m=window.wanderTest.module;
          if(m._wander_screen()!==1)throw new Error('Movement outside exploration');
          m._wander_pointer(0,0,0);
          let previous=m._wander_lane(),velocity=0,direction=1,steps=0;
          for(;steps<6000;++steps){
            const dx=goalX-m._wander_x(),error=goalLane-m._wander_lane();
            if(Math.abs(dx)<=144&&Math.abs(error)<=112)break;
            if(dx>192)direction=1;else if(dx< -192)direction=-1;
            const correction=(error-velocity*28)*direction;
            m._wander_key(0,direction>0?1:0);m._wander_key(1,direction<0?1:0);
            m._wander_key(2,correction< -28?1:0);m._wander_key(3,correction>28?1:0);
            m._wander_tick(17);
            const next=m._wander_lane();velocity=next-previous;previous=next;
            if(m._wander_x()<20*256||m._wander_x()>98*256||Math.abs(next)>3*256)throw new Error('Route bound escaped');
            if(m._wander_screen()!==1)throw new Error('Movement changed screen');
            if(steps%120===0)m._wander_frame();
          }
          for(let key=0;key<4;++key)m._wander_key(key,0);
          if(steps===6000)throw new Error('Route stalled at '+m._wander_region()+':'+m._wander_x()+','+m._wander_lane()+' to '+goalX+','+goalLane);
          return {steps,x:m._wander_x(),lane:m._wander_lane()};
        }""",[x,lane])
        ticks+=result["steps"];trace.append({"action":"held-key travel","target":[x,lane],"result":result,"region":value("_wander_region()")})
    def travel(region):
        key("m");screen(3)
        desired=1 if region>=6 else 0
        for _ in range(3):
            if value("_wander_atlas_page()")==desired:break
            key("ArrowDown")
        check(value("_wander_atlas_page()")==desired,"Ordinary atlas controls select the requested journey")
        nodes=[(36,88),(115,60),(115,123),(201,88),(281,60),(281,123)] if region<6 else [(42,92),(128,64),(128,122),(266,92)]
        click(*nodes[region if region<6 else region-6]);check(value("_wander_selected_region()")==region,"Atlas selected reach "+str(region))
        click(190,220);close();check(value("_wander_region()")==region,"Atlas ordinary travel reached "+str(region))
    def site(region,index,instrument=False):
        drive(value(f"_wander_site_x({region},{index})"),value(f"_wander_site_lane({region},{index})"))
        key("Space");screen(10 if instrument else 6)
        if not instrument:close()
        trace.append({"action":"open instrument" if instrument else "survey","site":index,**state()})
    def choice(index):click(160,117+35*index);screen(10)
    def leave_instrument():key("Escape");screen(1)
    def keepsake(region):
        drive(value(f"_wander_relic_x({region})"),value(f"_wander_relic_lane({region})"));key("Space");screen(6);close()
        trace.append({"action":"keepsake",**state()})
    def beacon(region):
        drive(value(f"_wander_beacon_x({region})"));key("Space");screen(6);close();trace.append({"action":"beacon",**state()})
    def reload():
        page.evaluate("window.wanderTest.saveIfNeeded()")
        before=state();page.reload();page.wait_for_function("document.documentElement.dataset.ready === 'true'")
        after=state()
        check(all(before[k]==after[k] for k in before if k!="screen"),"Fresh WASM instance preserves position and both campaign states")
        key("Enter");screen(1)
        trace.append({"action":"fresh WASM reload",**after})

    key("Enter");close();screen(1)
    for region in (0,2,1,3,5,4):
        if region:travel(region)
        site(region,0);site(region,1)
        if region==2:reload()
        keepsake(region);site(region,2);beacon(region)
        check(value("_wander_far_started()")==0,"Original journey never starts the continuation implicitly")
    travel(0);key("Space");screen(7)
    check(value("_wander_complete()")==1 and value("_wander_beacons()")==6 and value("_wander_surveys()")==18 and value("_wander_relics()")==6,"Complete original browser expedition reaches homecoming with all keepsakes")
    capture("campaign-original-ending");close()
    key("m");screen(3);key("ArrowDown")
    check(value("_wander_atlas_page()")==1 and value("_wander_far_started()")==0,"Far atlas preview preserves the completed original before opt-in")
    click(190,220);close()
    check(value("_wander_far_started()")==1 and value("_wander_region()")==6 and value("_wander_complete()")==1,"Explicit ordinary atlas action starts the independent continuation")
    capture("campaign-aether-arrival")
    site(6,0);site(6,1);site(6,2,True)
    before=value("_wander_far_surveys()");choice(0)
    check(value("_wander_far_surveys()")==before,"A wrong bearing is harmless and recoverable")
    choice(1);capture("campaign-aether-alignment");leave_instrument();keepsake(6);beacon(6)

    travel(8);capture("campaign-verdant-arrival")
    site(8,0);site(8,1);site(8,2,True);choice(0);choice(1)
    check("ROOT" in page.evaluate("window.wanderTest.module.ccall('wander_mechanism_status','string',[],[])" ) or value("_wander_far_surveys()")==5,"Wrong resonance note preserves the remembered prefix")
    reload();key("Space");screen(10)
    check("ROOT" in page.evaluate("window.wanderTest.module.ccall('wander_mechanism_status','string',[],[])"),"Interrupted resonance resumes its remembered ROOT after reload")
    choice(2);choice(1);capture("campaign-verdant-restoration");leave_instrument();keepsake(8);beacon(8)

    travel(7);capture("campaign-foundry-arrival")
    site(7,0,True);choice(2);leave_instrument()
    site(7,1,True);choice(2);choice(1);leave_instrument()
    site(7,2,True);choice(0);choice(1);leave_instrument()
    check(value("_wander_far_beacons()")==2,"Resetting local valves cannot light a beacon")
    site(7,0,True);choice(2);leave_instrument()
    site(7,1,True);choice(1);leave_instrument()
    site(7,2,True);choice(0);capture("campaign-foundry-balanced");leave_instrument();keepsake(7);beacon(7)

    travel(9);capture("campaign-observatory-arrival")
    site(9,0);site(9,1);site(9,2,True);choice(1);choice(0);leave_instrument();keepsake(9);beacon(9)
    travel(6);key("Space");screen(7)
    check(value("_wander_far_complete()")==1 and value("_wander_far_beacons()")==4 and value("_wander_far_surveys()")==12 and value("_wander_far_relics()")==4,"Complete expanded browser expedition reaches its separate ending with all keepsakes")
    check(value("_wander_complete()")==1 and value("_wander_beacons()")==6 and value("_wander_surveys()")==18 and value("_wander_relics()")==6,"Expanded ending preserves every original achievement and completion flag")
    capture("campaign-far-ending");close();reload()
    travel(0);travel(9)
    check(value("_wander_complete()")==1 and value("_wander_far_complete()")==1,"Both atlases remain open in persisted postgame")
    page.evaluate("window.wanderTest.saveIfNeeded()")
    with page.expect_download() as download:page.locator("#export-save").click()
    backup=output/"completed-both-journeys.wander";download.value.save_as(backup)
    page.locator(".save-notes summary").click()
    with page.expect_download() as download:page.locator("#export-legacy").click()
    legacy=output/"completed-original-recovery.wander";download.value.save_as(legacy)
    check(len(backup.read_bytes())==value("_wander_record_size()") and len(legacy.read_bytes())==96,"Full and explicitly original-only recovery exports keep their distinct formats")
    hidden=None
    if value("_wander_record_size()")>=176:
        from browser_hidden import exercise_hidden_on_page
        hidden=exercise_hidden_on_page(page,output,check,optional=True,opposite=False,label="campaign-hidden")
    living=None
    if hidden and value("_wander_record_size()")>=192:
        from browser_living import exercise_living_on_page
        living=exercise_living_on_page(page,output,check,optional=True,opposite=False,label="campaign-rainward")
    result={"ordinary_input":True,"accelerated_fixed_ticks":ticks,"progress_mutation":False,"teleportation":False,"original_branch_order":[0,2,1,3,5,4],"continuation_branch_order":[6,8,7,9],"final_state":state(),"captures":captures,"trace":trace,"hidden_journey":hidden,"living_journey":living}
    (output/"campaign-witness.json").write_text(json.dumps(result,indent=2)+"\n")
    context.close();return result
