"""Ordinary-input Hidden Ways witness against the compiled browser game.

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


def exercise_hidden_on_page(page, output: Path, check, *, optional: bool = True,
                            opposite: bool = False, label: str = "hidden") -> dict:
    trace, captures = [], []
    ticks = 0

    def value(expression):
        return page.evaluate("window.wanderTest.module." + expression)

    def state():
        return page.evaluate("""()=>{const m=window.wanderTest.module;const p=m._wander_record();return {
          region:m._wander_region(),x:m._wander_x(),lane:m._wander_lane(),screen:m._wander_screen(),
          edge:m._wander_route_edge(),lateral:m._wander_route_lateral(),solved:m._wander_hidden_solved(),
          started:m._wander_hidden_started(),ended:m._wander_hidden_complete(),
          found:[10,11,12,13].map(r=>m._wander_hidden_found(r)),routes:[10,11,12,13].map(r=>m._wander_hidden_routes(r)),
          settings:[0,1,2,3,4].map(i=>m._wander_hidden_setting(i)),flags:m.HEAPU8[p+54],
          original:[m._wander_complete(),m._wander_beacons(),m._wander_surveys(),m._wander_relics()],
          far:[m._wander_far_complete(),m._wander_far_beacons(),m._wander_far_surveys(),m._wander_far_relics()]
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
        desired = 2 if region >= 10 else 1 if region >= 6 else 0
        for _ in range(3):
            if value("_wander_atlas_page()") == desired:
                break
            key("ArrowUp")
        check(value("_wander_atlas_page()") == desired, label + ": keyboard atlas selects journey " + str(desired))
        nodes = [(36, 88), (115, 60), (115, 123), (201, 88), (281, 60), (281, 123)] if region < 6 else [(42, 92), (128, 64), (128, 122), (266, 92)]
        click(*nodes[region if region < 6 else region - (10 if region >= 10 else 6)])
        check(value("_wander_selected_region()") == region, label + ": atlas pointer selects reach " + str(region))
        click(230 if desired == 2 else 190, 220)
        close_story()
        check(value("_wander_region()") == region, label + ": ordinary travel reaches safe camp " + str(region))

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

    def optional_records():
        region = value("_wander_region()")
        for site in range(value(f"_wander_hidden_site_count({region})")):
            if value(f"_wander_hidden_site_action({region},{site})") in (0, 1) and not value(f"_wander_hidden_found({region})") & (1 << site):
                read(site)

    before_older = state()
    check(before_older["far"][0] == 1 and before_older["original"][0] == 1,
          label + ": third journey starts from retained independent earlier endings")
    key("m")
    screen(3)
    for _ in range(3):
        if value("_wander_atlas_page()") == 2:
            break
        key("ArrowUp")
    check(value("_wander_hidden_started()") == 0 and value("_wander_atlas_page()") == 2,
          label + ": third atlas preview does not start the expedition")
    click(190, 220)
    close_story()
    check(value("_wander_region()") == 10 and value("_wander_hidden_started()") == 1,
          label + ": explicit ordinary atlas action starts Hidden Ways")
    capture("meridian-entry")

    # This nested path specifically checks the map's saved return context.
    key("Escape"); screen(2); click(80,104); screen(3); key("l"); screen(11)
    paused = state()
    page.evaluate("window.wanderTest.module._wander_tick(100)")
    check(state() == paused, label + ": local route map pauses all movement/progression")
    capture("local-map")
    key("Escape"); screen(3); key("Escape"); screen(2); key("Escape"); screen(1)
    check(True, label + ": Pause/Atlas/Map back navigation preserves the original pause context")

    if not optional:
        key("Escape"); screen(2); click(80, 146); screen(5); click(290, 220)
        flags = state()["flags"]
        if flags & 4:
            click(160, 82)
        if not flags & 1:
            click(160, 114)
        key("Escape"); screen(2); key("Escape"); screen(1)
        check(state()["flags"] & 1 and not state()["flags"] & 4,
              label + ": complete alternative order runs with calm mode and guidance disabled")

    read(0 if opposite else 1)
    instrument(2); choice(0)
    check(value("_wander_hidden_solved()") == 0, label + ": incorrect Meridian bearing awards no restoration")
    leave(); reload(); instrument(2); choice(1); leave()
    check(value("_wander_hidden_solved()") == 1 and value("_wander_unlocked()") & (1 << 11) and value("_wander_unlocked()") & (1 << 12),
          label + ": Meridian opens two independently approachable middle reaches")
    capture("meridian-restored")
    if optional:
        optional_records()

    def delta():
        travel(11); capture("delta-entry"); instrument(0); choice(2); leave()
        check(not value("_wander_route_open(11)") & (1 << 7), label + ": wrong sluice setting keeps the causeway physically closed")
        read(1); instrument(2); choice(1)
        check(not value("_wander_hidden_solved()") & 2, label + ": an unsafe road cannot be latched")
        leave(); reload(); travel(11); instrument(0); choice(1); leave()
        check(value("_wander_route_open(11)") & (1 << 7), label + ": channel setting opens the actual causeway edge")
        route_to(7); move(55 * 256); reload(); capture("delta-open-causeway")
        instrument(2); choice(1); leave()
        check(value("_wander_hidden_solved()") & 2, label + ": inspecting flow and latching the safe crossing restores Delta")
        travel(11); instrument(0); choice(0); leave()
        check(value("_wander_route_open(11)") & (1 << 7), label + ": restored causeway remains recoverable after reversing its sluice")
        if optional:
            optional_records()
        reload()

    def works():
        travel(12); capture("works-entry"); instrument(0); choice(0); leave()
        move(target_edge=8); capture("works-connecting-path")
        instrument(1); choice(2); leave(); instrument(2); choice(0)
        check(not value("_wander_hidden_solved()") & 4, label + ": misconfigured far relay refuses network completion")
        leave(); reload(); instrument(1); choice(1); leave(); instrument(2); choice(0); leave()
        check(value("_wander_hidden_solved()") & 4, label + ": both inspected relay settings reconnect the whole signal line")
        capture("works-restored")
        if optional:
            optional_records()
        reload()

    order = [12, 11] if opposite else [11, 12]
    for index, region in enumerate(order):
        (works if region == 12 else delta)()
        if index == 0:
            check(not value("_wander_unlocked()") & (1 << 13), label + ": final crossing waits for both independent branches")
    travel(13); capture("crossing-entry")
    check(not value("_wander_route_open(13)") & (1 << 5), label + ": final road is visibly and physically closed before assurance")
    read(0); move(target_edge=8); instrument(1); choice(0); choice(1)
    check(not value("_wander_hidden_solved()") & 8, label + ": water or signal alone cannot open the last crossing")
    choice(2); leave()
    check(value("_wander_route_open(13)") & (1 << 5), label + ": both assurances open the final navigable road")
    route_to(5); move(95 * 256); reload(); capture("crossing-open")
    arrive(2); key("Space"); screen(7)
    check(value("_wander_hidden_complete()") == 1 and value("_wander_hidden_solved()") == 15,
          label + ": physically crossing the landscape reaches a distinct third ending")
    capture("third-ending"); close_story()
    if optional:
        optional_records()
    after = state()
    check(after["original"] == before_older["original"] and after["far"] == before_older["far"],
          label + ": third ending preserves both earlier campaigns exactly")
    count = value("_wander_hidden_discoveries()")
    check(count == 21 if optional else count < 21,
          label + (": all 21 field discoveries are obtainable" if optional else ": ending succeeds without collecting optional finds"))
    reload(); travel(0); travel(9); travel(10)
    key("j"); screen(4); capture("legacy-journal-access"); key("Escape"); screen(1)
    key("l"); screen(11); key("l"); screen(1)

    # Actual DOM pointer events exercise a single contact at the physical fork.
    click(160, 120)
    page.mouse.move(*point(70, 120)); page.mouse.down()
    steps = page.evaluate("""()=>{const m=window.wanderTest.module;let n=0;for(;n<1000&&m._wander_x()<41*256;++n)m._wander_tick(17);return n;}""")
    page.mouse.up(); click(160, 120); ticks += steps
    check(value("_wander_route_edge()") == 1, label + ": one browser pointer hold takes the physical left fork")
    capture("single-pointer-fork")
    click(32, 219); click(160, 120)
    steps = page.evaluate("""()=>{const m=window.wanderTest.module;let n=0;for(;n<1000&&m._wander_x()>26*256;++n)m._wander_tick(17);return n;}""")
    click(160, 120); ticks += steps
    check(value("_wander_route_edge()") == 0, label + ": ordinary reverse reconnects the fork to camp")
    stopped = state()
    page.mouse.move(*point(150, 120)); page.mouse.down(); page.mouse.move(*point(240, 130)); page.mouse.up()
    page.evaluate("window.wanderTest.module._wander_tick(100)")
    check(state()["x"] == stopped["x"], label + ": a drag across the centre cannot become a walk tap")
    reload()
    with page.expect_download() as download:
        page.locator("#export-save").click()
    backup = output / (label + "-completed-three-journeys.wander")
    download.value.save_as(backup)
    check(len(backup.read_bytes()) == value("_wander_record_size()"), label + ": completed three-journey backup has the full v3 record size")
    result = {"ordinary_input": True, "progress_mutation": False, "teleportation": False,
              "accelerated_fixed_ticks": ticks, "middle_order": order, "optional_discoveries": optional,
              "final_state": state(), "captures": captures, "trace": trace,
              "driver_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "backup_sha256": hashlib.sha256(backup.read_bytes()).hexdigest()}
    (output / (label + "-witness.json")).write_text(json.dumps(result, indent=2) + "\n")
    return result


def exercise_hidden_upgrade(browser, url, output, ready, check):
    """Opposite-order, optional-free journey from an immutable genuine v2 save."""
    fixture = ROOT / "tests/fixtures/far/far-complete-v2.wander.hex"
    data = bytes.fromhex(fixture.read_text())
    context = browser.new_context(viewport={"width": 390, "height": 844}, offline=True,
                                  has_touch=True, accept_downloads=True)
    page = context.new_page(); ready(page)
    # Use the public file-input transaction exactly once. An init script that
    # reseeded localStorage on every navigation would erase real resumed play.
    page.on("dialog", lambda dialog: dialog.accept())
    page.locator("#save-file").set_input_files({"name": fixture.name.replace(".hex", ""),
                                               "mimeType": "application/octet-stream", "buffer": data})
    page.wait_for_function("document.getElementById('save-status').textContent === 'JOURNAL RESTORED'")
    page.locator("#game").focus(); page.keyboard.press("Enter")
    page.wait_for_function("window.wanderTest.module._wander_screen() === 1")
    result = exercise_hidden_on_page(page, output, check, optional=False, opposite=True, label="hidden-v2-upgrade")
    result["fixture"] = {"file": fixture.name, "sha256": hashlib.sha256(data).hexdigest(),
                         "producer_commit": "3254d833604b06a920aeffe15b0194da48108d91"}
    # A real touchscreen tap also reaches the new local-map affordance.
    page.locator("#game").scroll_into_view_if_needed(); box = page.locator("#game").bounding_box()
    page.touchscreen.tap(box["x"] + 300 * box["width"] / 320, box["y"] + 12 * box["height"] / 240)
    page.wait_for_function("window.wanderTest.module._wander_screen() === 2")
    # The pause action happens on pointer-up and fences the next contact until
    # the normal adapter samples that physical release. Observe ordinary
    # animation frames; do not inject a release or change the controller fence.
    page.evaluate("() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)))")
    box = page.locator("#game").bounding_box()
    page.touchscreen.tap(box["x"] + 240 * box["width"] / 320, box["y"] + 146 * box["height"] / 240)
    page.wait_for_function("window.wanderTest.module._wander_screen() === 11")
    check(True, "Hidden v2 upgrade: actual single touchscreen taps open pause and the authoritative local map")
    (output / "hidden-v2-upgrade-witness.json").write_text(json.dumps(result, indent=2) + "\n")
    context.close()
    return result
