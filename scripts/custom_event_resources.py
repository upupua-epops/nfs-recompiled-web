"""Prepare Custom Event pages using the existing EA menu widgets."""

from fog_menu_resources import menu_sections
from garage_resources import section


TITLE = 'str_32352'
TRACK_TITLE = 'str_32353'
ROUND = 'str_32361'
ROUNDS = 'str_32362'
APPLY_EVENT = 'str_32450'
ROOM_HEADER = 'str_32452'


def read_menu(menus, name):
    return menu_sections((menus / (name + '.mnu')).read_bytes().decode('ascii'))


def save_menu(menus, name, chunks):
    (menus / (name + '.mnu')).write_bytes(''.join(chunks).encode('ascii'))


def prepare_local_opponent(menus):
    chunks = []
    for kind, fields, chunk in read_menu(menus, 'opponent'):
        name = fields.get('listname')
        if name == 'oppnumber':
            entry = {key: value for key, value in fields.items() if key != 'codelink'}
            # EA overlays Number and Opponent Skill at y=173 because only one
            # is normally visible. Custom Event needs both, so give Number
            # and each following row its own native 35-pixel menu slot.
            chunk = section(kind, **dict(entry, y=int(fields['y']) + 35,
                                         listname='cstopponents',
                                         codelink='cstopponents', maxvisitem=8))
        elif name == 'traffic':
            entry = {key: value for key, value in fields.items() if key != 'codelink'}
            chunk = section(kind, **dict(entry, y=int(fields['y']) + 35,
                                         listname='csttraffic',
                                         codelink='csttraffic', maxvisitem=5))
        elif kind == 'button' and fields.get('ypos') in ('5', '6'):
            chunk = section(kind, **dict(fields, y=int(fields['y']) + 35))
        elif kind == 'button' and fields.get('codelink') == 'escape':
            chunk = section(kind, **dict(fields, nextmenu='cstmain'))
        chunks.append(chunk)
    save_menu(menus, 'cstopp', chunks)


def prepare_custom_event(data):
    menus = data / 'fedata/menus'
    setup = read_menu(menus, 'setux')
    places = iter(((9, 155), (4, 190), (2, 225), (1, 260), (5, 295), (12, 330)))
    rows = ('main', 'mainsplt', 'connect', 'loadsave', 'garage0')
    present = tuple(fields.get('nextmenu') for kind, fields, _ in setup
                    if kind == 'button' and fields.get('buttontype') == 'tab')
    if present != rows:
        raise ValueError('Unexpected Game Setup destinations for Custom Event')
    chunks = []
    for kind, fields, chunk in setup:
        if kind == 'button' and fields.get('nextmenu') in rows:
            x, y = next(places)
            fields = dict(fields, x=x, y=y, ypos=rows.index(fields['nextmenu']) + 2 +
                          (fields['nextmenu'] != 'main'))
            chunks.append(section(kind, **fields))
            if fields['nextmenu'] == 'main':
                x, y = next(places)
                entry = {key: value for key, value in fields.items() if key not in ('codelink', 'help')}
                chunks.append(section(kind, **dict(entry, x=x, y=y, ypos=3, text=TITLE, nextmenu='cstmain')))
        else:
            chunks.append(chunk)
    save_menu(menus, 'setux', chunks)

    chunks = []
    for kind, fields, chunk in read_menu(menus, 'main'):
        if kind in ('button', 'cascade') and fields.get('ypos', '').isdigit() and \
                1 <= int(fields['ypos']) <= 6:
            # The native layout uses ypos to place setup rows. Reserve a row
            # below the five visible choices without changing their widgets.
            fields = dict(fields, y=int(fields['y']) + 54,
                          ypos=int(fields['ypos']) + 1)
            chunk = section(kind, **fields)
        if kind == 'text' and (fields.get('text') == 'kMenuMAINONEPLAYE001' or
                               fields.get('codelink') == 'shiftme'):
            # The Custom Event droplist already presents the current mode.
            continue
        if kind == 'title' or (kind == 'text' and fields.get('text') == 'kMenuMAINMainMenu002'):
            chunk = section(kind, **dict(fields, text=TITLE))
        if kind == 'button' and fields.get('nextmenu') == 'location':
            entry = {key: value for key, value in fields.items() if key != 'codelink'}
            chunk = section(kind, **dict(entry, text=TRACK_TITLE, nextmenu='cstloc'))
        elif kind == 'button' and fields.get('nextmenu') == 'opponent':
            entry = {key: value for key, value in fields.items() if key != 'codelink'}
            chunk = section(kind, **dict(entry, nextmenu='cstopp'))
        chunks.append(chunk)
        if kind == 'title':
            chunks.append(section('droplist', x=101, y=69, priority=0, maxvisitem=5,
                                  listname='cstmodes', invert=0, flip=0))
    save_menu(menus, 'cstmain', chunks)

    chunks = []
    for kind, fields, chunk in read_menu(menus, 'location'):
        if kind == 'droplist' and fields.get('listname') == 'tracks':
            chunk = section(kind, **dict(fields, listname='csttracks', codelink='hostonly', maxvisitem=10))
            chunk += section(kind, x=367, y=69, priority=1, codelink='cstpagedrop',
                             maxvisitem=7, listname='cstpages', invert=0, flip=0)
        elif kind == 'title' or (kind == 'text' and fields.get('text') == 'kMenuLOCATIONLOCATION001'):
            chunk = section(kind, **dict(fields, text=TRACK_TITLE))
        elif kind == 'button' and fields.get('codelink') == 'escape':
            chunk = section(kind, **dict(fields, nextmenu='cstmain'))
        elif kind == 'button' and fields.get('nextmenu') in ('records', 'trkinfo'):
            count = fields['nextmenu'] == 'trkinfo'
            label = ROUNDS if count else ROUND
            control = 'cstcount' if count else 'cstround'
            entry = {key: value for key, value in fields.items() if key != 'nextmenu'}
            row = 1 if count else 2
            y = 173 if count else 208
            chunk = section(kind, **dict(entry, x=5, y=y, ypos=row, text=label, listname=control,
                                        codelink=control, buttontype='arrowtab'))
            chunk += section('cascade', x=131, y=y + 1, priority=row,
                             codelink=control, text=label, maxvisitem=8,
                             listname=control, ypos=row, notitle=0)
        elif kind in ('button', 'cascade') and fields.get('ypos', '').isdigit() and 1 <= int(fields['ypos']) <= 5:
            row = int(fields['ypos']) + 2
            chunk = section(kind, **dict(fields, ypos=row, y=int(fields['y']) + 70,
                                              priority=row if kind == 'cascade' else fields['priority']))
        chunks.append(chunk)
    save_menu(menus, 'cstloc', chunks)

    prepare_local_opponent(menus)

    chunks = []
    for kind, fields, chunk in read_menu(menus, 'cstloc'):
        link = fields.get('codelink')
        if kind == 'droplist' and fields.get('listname') == 'csttracks':
            entry = {key: value for key, value in fields.items() if key != 'codelink'}
            chunk = section(kind, **dict(entry, x=101, y=122))
        elif kind == 'droplist' and link == 'cstpagedrop':
            chunk = section(kind, **dict(fields, x=367, y=122))
        elif kind == 'title' or (kind == 'text' and fields.get('text') == TRACK_TITLE):
            chunk = section(kind, **dict(fields, text=TITLE))
        elif kind == 'button' and link == 'escape':
            chunk = section(kind, **dict(fields, nextmenu='mainmult'))
        elif kind == 'button' and link == 'racenow':
            chunk = section(kind, **dict(fields, codelink='cstapply', text=APPLY_EVENT, nextmenu='mainmult'))
        elif kind == 'image' and link == 'trackimage':
            continue
        elif kind in ('button', 'cascade') and link not in ('cstround', 'cstcount'):
            continue
        elif kind in ('button', 'cascade'):
            chunk = section(kind, **dict(fields, maxvisitem=8, ypos=2 if link == 'cstround' else 1,
                                         x=4 if kind == 'button' else 130,
                                         y=(208 if link == 'cstround' else 173) + (kind == 'cascade')))
        chunks.append(chunk)
        if kind == 'title':
            chunks.append(section('droplist', x=101, y=69, priority=1, maxvisitem=2,
                                   listname='cstroommode', invert=0, flip=0))
    save_menu(menus, 'ipxevnt', chunks)

    # Keep EA's original menu linkage and widget order; the runtime hides this
    # registration button before native input and rendering.
    chunks = []
    linked = 0
    heading = 0
    for kind, fields, chunk in read_menu(menus, 'mainmult'):
        if kind == 'text' and fields.get('codelink') == 'shiftme' and fields.get('listname') == 'racetype':
            # EA's shiftme callback replaces the caption from its native mode,
            # which remains Single Race while the room runs a custom series.
            # Keep the same text widget and styling, but let its dynamic text ID
            # display the server plan's presentation without changing EA's mode.
            entry = {key: value for key, value in fields.items() if key not in ('codelink', 'listname')}
            chunk = section(kind, **dict(entry, text=ROOM_HEADER))
            heading += 1
        chunks.append(chunk)
        if kind == 'button' and fields.get('codelink') == 'hostonly NET_CLASS_BUTTON':
            entry = {key: value for key, value in fields.items() if key != 'listname'}
            chunks.append(section('button', **dict(entry, x=26, y=403, ypos=8,
                                                   codelink='cstroom', text=TITLE,
                                                   buttontype='tab', nextmenu='ipxevnt')))
            linked += 1
    if linked != 1 or heading != 1:
        raise ValueError('Expected native lobby class selector and heading')
    save_menu(menus, 'mainmult', chunks)
