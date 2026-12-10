"""Ordinary-input Rainward Commons witness against the compiled browser game.

The planner reads immutable graph/site metadata and live telemetry. It sends
only the game's public keys/pointers, DOM actions and fixed elapsed ticks;
it never writes position, progress, gates or mechanism state.
"""
from __future__ import annotations

import hashlib
import json
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def exercise_living_on_page(page, output: Path, check, *, optional: bool = True,
                            opposite: bool = False, label: str = "rainward") -> dict:
    trace, captures = [], []
    ticks = 0

    def value(expression):
        return page.evaluate("window.wanderTest.module." + expression)

    def state():
        return page.evaluate("""()=>{const m=window.wanderTest.module;return {
          region:m._wander_region(),x:m._wander_x(),lane:m._wander_lane(),screen:m._wander_screen(),
          edge:m._wander_route_edge(),lateral:m._wander_route_lateral(),repairs:m._wander_living_repairs(),
          started:m._wander_living_started(),ended:m._wander_living_complete(),
          found:[14,15].map(r=>m._wander_hidden_found(r)),routes:[14,15].map(r=>m._wander_hidden_routes(r)),
          settings:[0,1].map(i=>m._wander_living_setting(i)),
          earlier:[m._wander_complete(),m._wander_far_complete(),m._wander_hidden_complete(),m._wander_hidden_solved()]
        };}""")

    def screen(expected):
        page.wait_for_function("window.wanderTest.module._wander_screen() === " + str(expected), timeout=5000)

    def point(x, y):
        page.locator("#game").scroll_into_view_if_needed()
        box = page.locator("#game").bounding_box()
        return box["x"] + x * box["width"] / 320, box["y"] + y * box["height"] / 240

    def click(x, y):
        page.mouse.click(*point(x, y))

    def key(name):
        page.locator("#game").focus()
        page.keyboard.press(name)

    def close_story():
        for _ in range(4):
            if value("_wander_screen()") == 1:
                return
            check(value("_wander_screen()") in (6, 7, 9), label + ": story has an ordinary continue path")
            key("Enter")
        screen(1)

    def capture(name):
        page.wait_for_timeout(80)
        path = output / (label + "-" + name + ".png")
        page.locator("#game").screenshot(path=str(path))
        captures.append(path.name)
        trace.append({"action": "capture", "file": path.name, **state()})

    def graph():
        return page.evaluate("""()=>{const m=window.wanderTest.module,r=m._wander_region();return {
          region:r,open:m._wander_route_open(r),edges:Array.from({length:m._wander_route_edge_count(r)},(_,i)=>({
            from:m._wander_route_edge_from(r,i),to:m._wander_route_edge_to(r,i)
          }))
        };}""")

    def move(goal_x=None, target_edge=None, goal_lateral=0):
        nonlocal ticks
        result = page.evaluate("""([goal,target,goalLateral])=>{
          const m=window.wanderTest.module,r=m._wander_region(),start=m._wander_route_edge();
          if(m._wander_screen()!==1)throw new Error('Graph travel outside exploration');
          m._wander_pointer(0,0,0);
          let direction=1,side=0,endpoint=0,velocity=0,previous=m._wander_route_lateral();
          if(target!==null){
            const from=m._wander_route_edge_from(r,start),to=m._wander_route_edge_to(r,start);
            direction=to===m._wander_route_edge_from(r,target)?1:from===m._wander_route_edge_to(r,target)?-1:0;
            if(!direction)throw new Error('Planner requested disconnected edges');
            const node=direction>0?to:from;endpoint=m._wander_route_node_x(r,node);
            const choices=[];
            for(let e=0;e<m._wander_route_edge_count(r);++e)
              if((direction>0?m._wander_route_edge_from(r,e):m._wander_route_edge_to(r,e))===node)choices.push(e);
            choices.sort((a,b)=>m._wander_route_sample_y(r,a,endpoint+direction*4*256)-m._wander_route_sample_y(r,b,endpoint+direction*4*256));
            const index=choices.indexOf(target);if(index<0)throw new Error('Missing physical junction choice');
            side=choices.length===1?0:index===0?-1:index+1===choices.length?1:0;
          }
          let steps=0,maxStep=0,maxTurn=0;
          try{
            for(;steps<6000;++steps){
              const edge=m._wander_route_edge(),x=m._wander_x(),lateral=m._wander_route_lateral();
              if(target!==null){if(edge===target)break;if(edge!==start)throw new Error('Unexpected junction branch '+edge);}
              else{
                if(edge!==start)throw new Error('Walk left its requested edge');
                const dx=goal-x;if(Math.abs(dx)<=112&&Math.abs(goalLateral-lateral)<=112)break;
                if(dx>144)direction=1;else if(dx< -144)direction=-1;
              }
              const correction=((target===null?goalLateral:0)-lateral-velocity*28)*direction;
              let steer=correction>28?1:correction< -28?-1:0;
              if(target!==null&&Math.abs(endpoint-x)<2*256)steer=side*direction;
              const beforeY=m._wander_lane(),beforeHeading=m._wander_heading();
              m._wander_key(0,direction>0?1:0);m._wander_key(1,direction<0?1:0);
              m._wander_key(2,steer<0?1:0);m._wander_key(3,steer>0?1:0);m._wander_tick(17);
              const afterEdge=m._wander_route_edge(),afterX=m._wander_x(),afterY=m._wander_lane(),afterLateral=m._wander_route_lateral();
              const step=Math.abs(afterX-x)+Math.abs(afterY-beforeY);
              const turn=Math.abs(((m._wander_heading()-beforeHeading+32768)&65535)-32768);
              maxStep=Math.max(maxStep,step);maxTurn=Math.max(maxTurn,turn);
              if(step>180||turn>1400)throw new Error('Discontinuous graph movement '+step+'/'+turn);
              if(!(m._wander_route_open(r)&(1<<afterEdge))||Math.abs(afterLateral)>384)throw new Error('Closed edge/lateral bound escaped');
              if(afterX<m._wander_route_node_x(r,m._wander_route_edge_from(r,afterEdge))||afterX>m._wander_route_node_x(r,m._wander_route_edge_to(r,afterEdge)))throw new Error('Edge x bound escaped');
              if(afterY!==m._wander_route_sample_y(r,afterEdge,afterX)+afterLateral-64*256)throw new Error('Graph/world pose disagreement');
              if(m._wander_screen()!==1)throw new Error('Graph movement changed screen');
              velocity=afterLateral-previous;previous=afterLateral;
              if(steps%120===0)m._wander_frame();
            }
            if(steps===6000)throw new Error('Graph route stalled r='+r+' edge='+m._wander_route_edge()+' x='+m._wander_x()+' target='+target+' goal='+goal);
          }finally{for(let k=0;k<4;++k)m._wander_key(k,0);}
          return {steps,from:start,to:m._wander_route_edge(),x:m._wander_x(),lateral:m._wander_route_lateral(),maxStep,maxTurn};
        }""", [goal_x, target_edge, goal_lateral])
        ticks += result["steps"]
        trace.append({"action": "held-key graph travel", "region": value("_wander_region()"), "goal_x": goal_x,
                      "target_edge": target_edge, **result})

    def route_to(target):
        g = graph()
        start = value("_wander_route_edge()")
        parents, queue = {start: start}, deque([start])
        while queue and target not in parents:
            current = queue.popleft()
            edge = g["edges"][current]
            for candidate, following in enumerate(g["edges"]):
                if candidate in parents or not g["open"] & (1 << candidate):
                    continue
                if edge["to"] != following["from"] and edge["from"] != following["to"]:
                    continue
                parents[candidate] = current
                queue.append(candidate)
        check(target in parents, label + ": requested route is connected through authoritative open edges")
        path, edge = [], target
        while edge != start:
            path.append(edge)
            edge = parents[edge]
        for edge in reversed(path):
            move(target_edge=edge)

    def arrive(site):
        region = value("_wander_region()")
        route_to(value(f"_wander_hidden_site_edge({region},{site})"))
        move(value(f"_wander_hidden_site_x({region},{site})"), goal_lateral=value(f"_wander_hidden_site_lateral({region},{site})"))
        check(value("_wander_nearby_kind()") != 0 and value("_wander_nearby_index()") == site,
              label + ": physically reached contextual site " + str(region) + "/" + str(site))

    def read(site):
        arrive(site)
        key("Space")
        check(value("_wander_screen()") in (6, 7), label + ": inspected a physical field record")
        close_story()
        region = value("_wander_region()")
        check(value(f"_wander_hidden_found({region})") & (1 << site), label + ": discovery persisted in authoritative campaign")

    def instrument(site):
        arrive(site)
        key("Space")
        screen(10)

    def choice(index):
        click(160, 117 + index * 35)
        screen(10)
        trace.append({"action": "visible mechanism choice", "choice": index, **state()})

    def leave():
        key("Escape")
        screen(1)

    def travel(region):
        key("m")
        screen(3)
        desired = 3 if region >= 14 else 2 if region >= 10 else 1 if region >= 6 else 0
        for _ in range(4):
            if value("_wander_atlas_page()") == desired:
                break
            key("ArrowUp")
        check(value("_wander_atlas_page()") == desired, label + ": keyboard atlas selects journey " + str(desired))
        nodes = [(85,82),(236,111)] if region>=14 else [(36, 88), (115, 60), (115, 123), (201, 88), (281, 60), (281, 123)] if region < 6 else [(42, 92), (128, 64), (128, 122), (266, 92)]
        click(*nodes[region if region < 6 else region - (14 if region >= 14 else 10 if region >= 10 else 6)])
        check(value("_wander_selected_region()") == region, label + ": atlas pointer selects reach " + str(region))
        click(230 if desired >= 2 else 190, 220)
        close_story()
        check(value("_wander_region()") == region, label + ": ordinary travel reaches safe camp " + str(region))
        if region >= 14:
            page.evaluate('window.wanderTest.refreshUi()')
            expected = 'RAINCATCHER CROWN' if region == 14 else 'THE WILLOW ENGINE'
            check(page.locator('#region-name').inner_text() == expected,
                  label + ': browser frame names the actual new reach ' + expected)

    def reload():
        key("p")
        page.evaluate("window.wanderTest.saveIfNeeded()")
        before = state()
        page.reload()
        page.wait_for_function("document.documentElement.dataset.ready === 'true'", timeout=30000)
        after = state()
        differences = {k: [before[k], after[k]] for k in before if k != "screen" and before[k] != after[k]}
        check(not differences, label + ": fresh WASM preserves exact branch pose, settings, mechanisms and all journeys" +
              ("; differences=" + json.dumps(differences) if differences else ""))
        key("Enter")
        screen(1)
        trace.append({"action": "persist and reopen", **after})

    check(value("_wander_hidden_complete()") and not value("_wander_living_started()"),label+": completed predecessor enters without replay")
    key("m"); screen(3)
    for _ in range(4):
        if value("_wander_atlas_page()") == 2: break
        key("ArrowUp")
    click(250,141); screen(3)
    check(value("_wander_atlas_page()")==3 and not value("_wander_living_started()"),label+": discoverable Rainward preview keeps start explicit")
    capture("preview")
    key("Enter");close_story()
    check(value("_wander_unlocked()") & 49152 == 49152,label+": both linked reaches open together")
    read(1);reload();capture("reservoir-pressure-crest")
    order=[2,1] if opposite else [1,2]
    for route in order:
        garden=route==2;repair=2 if garden else 1;site=4 if garden else 3
        travel(14);instrument(0);choice(route);leave();reload()
        travel(15);instrument(0);choice(0);choice(route);leave();reload()
        instrument(site);prior=value("_wander_living_repairs()");choice(0)
        check(value("_wander_living_repairs()")==prior,label+": repair requires physically inspected local evidence")
        leave();read(2 if garden else 1);instrument(site);choice(1);choice(2);choice(0);leave()
        check(value("_wander_living_repairs()") & repair,label+": supplied physical repair persists")
        reload();route_to(7 if garden else 3)
        edge=7 if garden else 3
        endpoints=page.evaluate("""e=>{const m=window.wanderTest.module,r=m._wander_region();return [m._wander_route_node_x(r,m._wander_route_edge_from(r,e)),m._wander_route_node_x(r,m._wander_route_edge_to(r,e))]}""",edge)
        move(sum(endpoints)//2);capture("garden-restored" if garden else "mill-restored");reload()
        if optional:
            for site in (5,7,6):read(site)
    travel(14);instrument(0);choice(0);leave();reload()
    check(value("_wander_route_open(14)") & 164 == 164,label+": dry spillway and both repaired return routes coexist")
    if optional:
        for site in (3,4,5):read(site)
    key("l");screen(11);capture("local-routes");key("l");screen(1)
    route_to(5);move(99*256);reload();capture("return-road")
    arrive(2);key("Space");screen(7)
    check(value("_wander_living_complete()")==1,label+": fourth ending requires ordinary traversal to lookout")
    capture("ending");close_story();reload()
    for region in (15,0,9,13,14):travel(region)
    check(all(state()["earlier"][:3]) and state()["repairs"]==3,label+": all earlier endings and repaired paths survive postgame")
    if not page.locator("#export-hidden").is_visible():page.locator(".save-notes summary").click()
    with page.expect_download() as download:page.locator("#export-hidden").click()
    legacy=output/(label+"-hidden-only.wander");download.value.save_as(legacy)
    check(len(legacy.read_bytes())==176 and legacy.read_bytes()[40]==10,label+": explicit v3 recovery retains earlier journeys at safe Meridian camp")
    with page.expect_download() as download:page.locator("#export-save").click()
    backup=output/(label+"-four-journeys.wander");download.value.save_as(backup)
    check(len(backup.read_bytes())==192,label+": complete v4 journal retains all four journeys")
    result={"ordinary_input":True,"progress_mutation":False,"teleportation":False,
            "accelerated_fixed_ticks":ticks,"repair_order":order,"optional_discoveries":optional,
            "final_state":state(),"captures":captures,"trace":trace,
            "driver_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
            "backup_sha256":hashlib.sha256(backup.read_bytes()).hexdigest()}
    (output/(label+"-witness.json")).write_text(json.dumps(result,indent=2)+"\n")
    return result


def exercise_living_upgrade(browser,url,output,ready,check):
    fixture=ROOT/"tests/fixtures/hidden/hidden-complete-v3.wander.hex"
    data=bytes.fromhex(fixture.read_text())
    context=browser.new_context(viewport={"width":390,"height":844},offline=True,has_touch=True,accept_downloads=True)
    page=context.new_page();ready(page);page.on("dialog",lambda dialog:dialog.accept())
    page.locator("#save-file").set_input_files({"name":"hidden-complete-v3.wander","mimeType":"application/octet-stream","buffer":data})
    page.wait_for_function("document.getElementById('save-status').textContent === 'JOURNAL RESTORED'")
    page.locator("#game").focus();page.keyboard.press("Enter")
    page.wait_for_function("window.wanderTest.module._wander_screen()===1")
    result=exercise_living_on_page(page,output,check,optional=False,opposite=True,label="rainward-v3-upgrade")
    result["fixture"]={"file":fixture.name,"sha256":hashlib.sha256(data).hexdigest(),"producer_commit":"6c3a013c1957daa47b718a858ca4d8a9f75ece2d"}
    page.locator("#game").scroll_into_view_if_needed();box=page.locator("#game").bounding_box()
    page.touchscreen.tap(box["x"]+300*box["width"]/320,box["y"]+12*box["height"]/240)
    page.wait_for_function("window.wanderTest.module._wander_screen()===2")
    page.evaluate("() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)))")
    box=page.locator("#game").bounding_box()
    page.touchscreen.tap(box["x"]+240*box["width"]/320,box["y"]+146*box["height"]/240)
    page.wait_for_function("window.wanderTest.module._wander_screen()===11")
    check(True,"Rainward: actual single touchscreen contacts open the native local map")
    (output/"rainward-v3-upgrade-witness.json").write_text(json.dumps(result,indent=2)+"\n")
    context.close();return result
