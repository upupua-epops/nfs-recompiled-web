"""Stage the native Controls reference for the web input adapters."""

import json
from pathlib import Path
import re

from fog_menu_resources import menu_sections

TEXT_BASE = 0x7f20


def section(kind, fields):
    return f'[{kind}]\r\n' + ''.join(f'{key}={value}\r\n' for key, value in fields.items()) + '\r\n'


def prepare_web_controls(data, shortcuts_file):
    shortcuts = json.loads(Path(shortcuts_file).read_text())
    codes = [entry['code'] for entry in shortcuts]
    if (len(codes) != len(set(codes)) or len(codes) != 3 or
            any(not re.fullmatch(r'Key[A-Z]', code) for code in codes)):
        raise ValueError('Unexpected web race audio shortcuts')

    labels = []

    def text_id(label):
        labels.append(label)
        return f'str_{TEXT_BASE + len(labels) - 1}'

    menu_dir = data / 'fedata/menus'
    controls = menu_dir / 'control1.mnu'
    original = controls.read_bytes().decode('ascii')
    predefined = [(fields, block) for kind, fields, block in menu_sections(original)
                  if kind == 'button' and fields.get('nextmenu') == 'hardkeys']
    if len(predefined) != 1:
        raise ValueError('Missing native Predefined Keys button')
    fields, block = predefined[0]
    if fields['ypos'] != '6' or any(kind == 'button' and row.get('ypos') in {'1', '7'}
                                    for kind, row, _ in menu_sections(original)):
        raise ValueError('The native Controls button position has changed')
    link = dict(fields, text=text_id('Web Controls'), nextmenu='webkeys', ypos=7)
    xbox = dict(fields, text=text_id('Xbox Controller'), nextmenu='xboxpad', ypos=1)
    controls.write_bytes(original.replace(block, block + section('button', link) + section('button', xbox)).encode('ascii'))

    template = menu_sections((menu_dir / 'funkeys.mnu').read_bytes().decode('ascii'))
    art = ''.join(block for kind, fields, block in template
                  if kind == 'image' and fields.get('image') in {'bgn1', 'mask', 'brng', 'nbal'})
    back = next(block for kind, fields, block in template
                if kind == 'button' and fields.get('codelink') == 'escape')
    title = next(dict(fields) for kind, fields, _ in template
                 if kind == 'text' and fields.get('text') == 'kMenuFUNKEYSFUNCTION001')
    title['text'] = text_id('Web Controls')
    title['x'] = 123
    page = [art, back, section('text', title)]

    def line(x, y, label, color=0):
        page.append(section('text', dict(x=x, y=y, priority=9, text=text_id(label),
                                         texttype=0, color=color, italic=0,
                                         scale='0.000000', ypos=0, align=0)))

    line(132, 101, 'RACE AUDIO', 2)
    for y, binding in zip((127, 151, 175), shortcuts):
        page.append(section('image', dict(x=134, y=y, priority=11, image='sbut', fadelevel=95)))
        line(143, y, binding['code'][3:])
        line(167, y, binding['label'])
    voice_keys = [entry['code'][3:] for entry in shortcuts if entry['action'] != 'music']
    line(132, 205, f'EA assignments take priority. {" and ".join(voice_keys)} require IPX voice.')
    line(132, 245, 'IPX WEB MENUS', 2)
    line(134, 270, 'Room choices: Up / Down, Tab / Shift+Tab')
    line(134, 293, 'First / last: Home / End')
    line(134, 316, 'Select: Enter / Space. Cancel: Esc')
    line(134, 339, 'Focused roster: Up / Down (1 row)')
    line(134, 362, 'Page Up / Down or Home / End (8 rows)')
    line(132, 405, 'Fullscreen and touch actions use on-screen buttons.')
    if any(not 0 < len(label) < 96 for label in labels) or len(labels) > 32:
        raise ValueError('Web Controls strings exceed the native reference limits')
    (menu_dir / 'webkeys.mnu').write_bytes(''.join(page).encode('ascii'))
    title['text'] = text_id('Xbox Controller')
    page = [art, back, section('text', title)]
    line(132, 385, 'Left stick: steer. RT / LT: throttle / brake.')
    line(132, 407, 'D-pad / left stick: move. A: select. B: back.')
    line(132, 429, 'Menu: pause. Hold View for audio shortcuts.')
    if len(labels) > 32:
        raise ValueError('Too many native web control labels')
    (menu_dir / 'xboxpad.mnu').write_bytes(''.join(page).encode('ascii'))
    (data / 'web-controls.txt').write_bytes(('\n'.join(labels) + '\n').encode('ascii'))
