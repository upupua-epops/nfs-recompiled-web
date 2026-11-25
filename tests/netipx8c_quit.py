"""Confirm Quit with native menu mouse targets verified in Safari captures."""

from time import monotonic, sleep


def confirm_main_menu(*, js, click, expect, snapshot, tag):
    def choose(x, y):
        point = js(f"""
            const r = document.querySelector('#canvas').getBoundingClientRect();
            return [Math.round(r.x+r.width*{x}), Math.round(r.y+r.height*{y})];
        """)
        click(*point)

    expect([("quit to", "main menu", "race results", "cancel")], 14)
    snapshot(tag + "-destination")
    choose(.49, .444)
    expect([("quit race", "yes", "no")], 14)
    snapshot(tag + "-confirmation-default")
    choose(.471, .538)


def confirm_client_game_setup(*, key, gold_selection, expect, snapshot, tag):
    def highlighted(choices, wanted=None):
        deadline = monotonic() + 3
        while monotonic() < deadline:
            selected = gold_selection(choices)
            if selected in choices and (wanted is None or selected == wanted):
                return selected
            sleep(.15)
        raise RuntimeError(f'Could not verify native Quit highlight {wanted or tuple(choices)}')

    expect([('quit to', 'game setup', 'system', 'cancel')], 14)
    snapshot(tag + '-destination')
    choices = {'setup': (.487, .473), 'system': (.487, .533), 'cancel': (.487, .597)}
    selected = highlighted(choices)
    while selected != 'setup':
        key('up')
        selected = highlighted(choices, 'system' if selected == 'cancel' else 'setup')
    snapshot(tag + '-game-setup-selected')
    key('enter')

    confirmation = ('disconnect?', 'yes', 'no')
    setup = ('one player', 'two players', 'connect players')
    outcome = expect([confirmation, setup], 14)
    if all(word in outcome for word in confirmation):
        snapshot(tag + '-confirmation-default')
        choices = {'yes': (.465, .538), 'no': (.547, .538)}
        if highlighted(choices) == 'no':
            key('left')
            highlighted(choices, 'yes')
        key('enter')
        expect([setup], 14)
