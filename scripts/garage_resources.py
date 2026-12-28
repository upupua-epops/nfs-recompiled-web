"""Stage the Garage as a set of EA menu resources."""

import unicodedata

from fog_menu_resources import menu_sections


# str_<decimal ID> is EA's direct text-ID syntax. These strings resolve in
# the Garage adapter, leaving every original language table byte intact.
TEXT = {name: 0x7e00 + index for index, name in enumerate(
    ('title', 'locked', 'unlocked'))}


def label(name):
    return f'str_{TEXT[name]}'


def section(kind, **fields):
    return f'[{kind}]\r\n' + ''.join(f'{key}={value}\r\n' for key, value in fields.items()) + '\r\n'


def button(name, target, x, y, position):
    return section('button', x=x, y=y, priority=9, text=label(name),
                   nextmenu=target, buttontype='tab', listpos=0, listoff=0,
                   ypos=position, align=0)


def native_assets(menu_dir):
    return {name: menu_sections((menu_dir / name).read_bytes().decode('ascii'))
            for name in ('setup.mnu', 'car1.mnu', 'compare.mnu')}


def prepare_garage(data, addons):
    menus = data / 'fedata/menus'
    stock = native_assets(menus)
    setup = stock['setup.mnu']
    load, load_block = next((fields, chunk) for kind, fields, chunk in setup
                            if kind == 'button' and fields.get('codelink') == 'SETUP_LOADBUTTON')
    entry = {key: value for key, value in load.items() if key not in ('help', 'codelink')}
    entry.update(x=9, y=int(load['y']) + 35, ypos=int(load['ypos']) + 1,
                 text=label('title'), nextmenu='garage0')
    # Only the persistent client loads the derivative. IPX uses stock Setup.
    setup_text = ''.join(chunk for _, _, chunk in setup)
    if setup_text.count(load_block) != 1:
        raise ValueError('Unexpected Game Setup menu')
    (menus / 'setux.mnu').write_bytes(setup_text.replace(
        load_block, load_block + section('button', **entry)).encode('ascii'))

    player = stock['car1.mnu']
    compare = stock['compare.mnu']
    images = ''.join(chunk for kind, fields, chunk in compare
                     if kind == 'image' and fields.get('image') in {'cpbg', 'ccmk', 'brng', 'nbal', '3btt'})
    if len(menu_sections(images)) != 5:
        raise ValueError('Unexpected Car Compare background')
    back = next(dict(fields) for kind, fields, _ in player
                if kind == 'button' and fields.get('codelink') == 'escape')
    back['nextmenu'] = 'setup'
    model = next(dict(fields) for kind, fields, _ in player
                 if kind == 'obj3d' and fields.get('codelink') == 'CAR_SELECT_OBJ3DP1')
    model.update(codelink='addon_garage_model', wpos_start_x='1.65', wpos_start_y='1.2',
                 wpos_start_z='7.8', usercontroled=0)
    page = section('title', x=0, y=0, priority=0, text=label('title'))
    page += images + section('text', x=101, y=17, priority=0, text=label('title'), texttype=1,
                             color=0, italic=10, scale='0.000000', ypos=0, align=0)
    page += section('obj3d', **model)
    for index, group in enumerate(('locked', 'unlocked')):
        page += button(group, f'garage{index}', 4, 123 + 35 * index, index)
    page += section('droplist', x=238, y=70, priority=0, maxvisitem=10,
                    listname='garagecars', invert=0, flip=0)
    page += section('button', **back)
    for index in range(2):
        (menus / f'garage{index}.mnu').write_bytes(page.encode('ascii'))

    (data / 'addon-garage.tsv').write_bytes(garage_manifest(addons))


def garage_manifest(addons):

    def sort_key(row):
        name, car_id = row[1]['name'], row[0]
        return unicodedata.normalize('NFKD', name.casefold()), car_id

    rows = ['NFS3-GARAGE-1\n']
    for car_id, entry in sorted(addons.items(), key=sort_key):
        name = ''.join(c if c.isprintable() else ' ' for c in entry['name']).strip() or car_id
        rows.append(f'{car_id}\t{entry["class"]}\t{int(entry["police"])}\t{name}\n')
    return ''.join(rows).encode('cp1252', 'replace')
