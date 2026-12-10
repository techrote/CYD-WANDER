"""Focused DOM input ownership witness against the real compiled game.

Uses normal browser keyboard/mouse input. Only elapsed simulation time and
read-only telemetry use the public WASM boundary; progress is never injected.
"""


def exercise_shell_input(page, check):
    def value(name):
        return page.evaluate('window.wanderTest.module.' + name + '()')

    def tick():
        page.evaluate('window.wanderTest.module._wander_tick(100)')

    check(value('_wander_screen') == 1, 'Input ownership witness starts in ordinary exploration')
    page.locator('#game').focus()
    page.evaluate('''()=>{
      window.shellKeyCalls=[];window.shellKeyOriginal=wanderTest.module._wander_key;
      wanderTest.module._wander_key=(key,down)=>{shellKeyCalls.push([key,down]);return shellKeyOriginal(key,down);};
    }''')
    aliases = []
    for first, second, axis, sign, action in (
        ('w', 'ArrowUp', '_wander_x', 1, 0),
        ('s', 'ArrowDown', '_wander_x', -1, 1),
        ('a', 'ArrowLeft', '_wander_heading', -1, 2),
        ('d', 'ArrowRight', '_wander_heading', 1, 3),
    ):
        if action >= 2:
            # The original game's framing eases back after steering. Let that
            # ordinary neutral recovery finish before testing the other side.
            page.evaluate('()=>{for(let n=0;n<30;++n)wanderTest.module._wander_tick(100);}')
        page.evaluate('window.shellKeyCalls=[]')
        page.keyboard.down(first)
        page.keyboard.down(second)
        tick()
        before = value(axis)
        page.keyboard.up(first)
        tick()
        remaining = value(axis)
        delta = remaining - before
        if action >= 2:
            delta = (delta + 32768) % 65536 - 32768
        check(sign * delta > 0,
              f'Releasing {first} preserves the still-held {second} action')
        check(page.evaluate('shellKeyCalls') == [[action, 1]],
              f'The compiled controller sees one held action until both {first}/{second} keys release')
        page.keyboard.up(second)
        released = value(axis)
        tick()
        stopped = value(axis)
        check(page.evaluate('shellKeyCalls') == [[action, 1], [action, 0]],
              f'Releasing both {first}/{second} aliases releases the production action once')
        if action < 2:
            check(stopped == released, f'Releasing both {first}/{second} aliases stops translation')
        aliases.append({'keys': [first, second], 'axis': axis,
                        'before_release': before, 'one_held': remaining,
                        'final_release': released, 'both_released': stopped})
    page.evaluate('wanderTest.module._wander_key=window.shellKeyOriginal')

    canvas = page.locator('#game')
    canvas.scroll_into_view_if_needed()
    box = canvas.bounding_box()
    page.evaluate("document.getElementById('game').addEventListener('pointerdown',e=>window.shellPointer=e.pointerId,{once:true})")
    page.mouse.move(box['x'] + 20 * box['width'] / 320,
                    box['y'] + 110 * box['height'] / 240)
    page.mouse.down()
    pointer = page.evaluate('window.shellPointer')
    check(page.evaluate('id=>document.getElementById("game").hasPointerCapture(id)', pointer),
          'Ordinary mouse contact owns a real browser pointer capture')
    for event in ('pointercancel', 'lostpointercapture'):
        page.evaluate("([type,id])=>document.getElementById('game').dispatchEvent(new PointerEvent(type,{pointerId:id+700,isPrimary:false}))",
                      [event, pointer])
        check(value('_wander_screen') == 1, 'Unrelated pointer ' + event + ' cannot pause the owned contact')
    page.evaluate("id=>document.getElementById('game').dispatchEvent(new PointerEvent('pointercancel',{pointerId:id,isPrimary:true}))", pointer)
    check(value('_wander_screen') == 2, 'Cancellation of the owned contact stops movement and pauses')
    check(not page.evaluate('id=>document.getElementById("game").hasPointerCapture(id)', pointer),
          'Cancellation releases the actual browser capture')
    page.mouse.up()
    page.keyboard.press('Escape')
    check(value('_wander_screen') == 1, 'Ordinary Escape resumes after owned-contact cancellation')

    page.keyboard.down('w')
    page.keyboard.down('ArrowUp')
    page.evaluate("window.dispatchEvent(new Event('blur'))")
    check(value('_wander_screen') == 2, 'Blur pauses a pair of held equivalent keys')
    page.keyboard.up('w')
    page.keyboard.up('ArrowUp')
    page.keyboard.press('Escape')
    before = value('_wander_x')
    tick()
    check(value('_wander_x') == before, 'Blur and resume leave no latched keyboard action')
    page.keyboard.down('ArrowUp')
    tick()
    page.keyboard.up('ArrowUp')
    check(value('_wander_x') > before, 'A fresh physical key press works after blur recovery')
    return {'ordinary_dom_input': True, 'progress_mutation': False,
            'elapsed_tick_ms': 100, 'aliases': aliases, 'pointer_ownership': 'PASS'}
