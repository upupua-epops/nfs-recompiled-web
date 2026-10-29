"""Deterministic staging-only text/menu overlay; reference inputs stay untouched."""
import json
import re
import struct
from pathlib import Path
from modern_inputs import fingerprint

LABELS=('Off','Original','Medium','High','Extreme')
LANGUAGES=('eng','fre','ger','ita','spa','swe')
FIRST_ID=1955

def menu_sections(text):
    """Read section properties without normalizing/reordering resource bytes."""
    result=[]
    for chunk in re.split(r'(?m)(?=^\[)',text):
        if not chunk:continue
        header=re.match(r'\[([^\]]+)\]\r\n',chunk)
        if not header:raise ValueError('Invalid menu section header')
        fields={}
        for line in chunk[header.end():].split('\r\n'):
            if not line:continue
            if '=' not in line:raise ValueError('Invalid menu property')
            key,value=line.split('=',1)
            if key in fields:raise ValueError('Duplicate menu property: '+key)
            fields[key]=value
        result.append((header[1],fields,chunk))
    return result

def validate_menu_placement(menus):
    result={}
    for name,text in menus.items():
        sections=menu_sections(text)
        fog=[(kind,fields) for kind,fields,_ in sections if fields.get('listname')=='fog']
        if name=='advgrph.mnu':
            if len(fog)!=2 or [kind for kind,_ in fog]!=['button','cascade']:
                raise ValueError('Advanced must contain one Fog selector/cascade pair')
            if fog[0][1].get('buttontype')!='arrowtab' or fog[1][1].get('maxvisitem')!='5':
                raise ValueError('Invalid Advanced Fog navigation capacity')
            result[name]=1
        else:
            if fog:raise ValueError('Fog is restricted to Advanced Graphics: '+name)
            result[name]=0
        if name=='graphics.mnu':
            buttons=[f for kind,f,_ in sections if kind=='button' and 'ypos' in f]
            if [int(f['ypos']) for f in buttons]!=list(range(9)):
                raise ValueError('Main Graphics row order/count differs from original')
            if buttons[-1].get('nextmenu')!='advgrph' or buttons[-1].get('buttontype')!='tab':
                raise ValueError('Advanced link must remain at original row 8')
    return result

def strings(data):
    if len(data)<4:raise ValueError('Truncated text table')
    first,=struct.unpack_from('<I',data)
    if first%4 or first>len(data):raise ValueError('Invalid text offset table')
    offsets=struct.unpack_from('<'+'I'*(first//4),data)
    if any(o<first or o>=len(data) for o in offsets):raise ValueError('Invalid text offset')
    return [data[o:data.index(b'\0',o)] for o in offsets]

def extend_text(data):
    before=strings(data)
    if len(before)!=FIRST_ID:raise ValueError('Unsupported/already adapted language table')
    offsets=struct.unpack_from('<'+'I'*FIRST_ID,data)
    extra=b''.join(s.encode('ascii')+b'\0' for s in LABELS)
    next_offset=len(data)+20;new=[]
    for s in LABELS:new.append(next_offset);next_offset+=len(s)+1
    derived=struct.pack('<'+'I'*(FIRST_ID+5),*(o+20 for o in offsets),*new)+data[FIRST_ID*4:]+extra
    after=strings(derived)
    if after[:FIRST_ID]!=before or after[FIRST_ID:]!=[s.encode() for s in LABELS]:raise ValueError('Text overlay corrupted existing IDs')
    return derived

def transform_menu(name,data):
    s=data.decode('ascii')
    actions={'graphics.mnu':('DONE_GRAPHICS_OPTIOINS','CANCEL_GRAPHICS_OPTIONS'),
             'advgrph.mnu':('DONE_ADVGRAPHICS_OPTIOINS','CANCEL_ADVGRAPHICS_OPTIONS'),
             'psgraph.mnu':('PSGRAPH_DONE','PSGRAPH_CANCEL')}
    done,cancel=actions[name]
    for old in [f'codelink=escape {done}\r\n',f'codelink={cancel}\r\n']:
        if s.count(old)!=1:raise ValueError('Unexpected Graphics action structure: '+name)
    s=s.replace(f'codelink=escape {done}\r\n',f'codelink={done}\r\n').replace(f'codelink={cancel}\r\n',f'codelink=escape {cancel}\r\n')
    if name=='graphics.mnu':
        marker='[button]\r\nbuttontype=tab\r\nypos=8\r\n'
        if s.count(marker)!=1 or 'listname=fog' in s:raise ValueError('Unexpected Graphics row layout')
        # No added row: Advanced retains original ordinal 8 and existing links.
    elif name=='psgraph.mnu':
        fog=[chunk for kind,fields,chunk in menu_sections(s) if fields.get('listname')=='fog']
        if len(fog)!=1:raise ValueError('Unexpected pause Fog row count')
        s=s.replace(fog[0],'',1) # Only Advanced exposes Fog; other pause rows retain their coordinates.
    elif 'listname=fog\r\n' not in s:raise ValueError('Fog binding missing')
    validate_menu_placement({name:s})
    return s.encode('ascii')

def adapt_tree(root):
    root=Path(root);changes=[]
    for language in LANGUAGES:
        path=root/'fedata/text'/('text.'+language);before=fingerprint(path)
        path.write_bytes(extend_text(path.read_bytes()));changes.append({'path':path.relative_to(root).as_posix(),'before':before,'after':fingerprint(path)})
    for name in ('graphics.mnu','advgrph.mnu','psgraph.mnu'):
        path=root/'fedata/menus'/name;before=fingerprint(path)
        path.write_bytes(transform_menu(name,path.read_bytes()));changes.append({'path':path.relative_to(root).as_posix(),'before':before,'after':fingerprint(path)})
    placement=validate_menu_placement({name:(root/'fedata/menus'/name).read_bytes().decode('ascii')
                                      for name in ('graphics.mnu','advgrph.mnu','psgraph.mnu')})
    info={'version':2,'placement':'advanced-only','selectors':placement,'firstTextId':FIRST_ID,'labels':LABELS,'languages':LANGUAGES,'changes':changes,
          'note':'Fog is edited only in Advanced Graphics. New level labels are English in all six languages; existing strings/IDs retained. Escape cancels Graphics. No renderer tables altered.'}
    (root/'web-fog-menu.json').write_text(json.dumps(info,indent=2)+'\n')
    return info
