"""Generate isolated loader bindings, integrity checks and collision evidence.

All emitted PE bytes/pointers stay in ignored output. No operational registration
or code-generation change is made to the game's existing translation.
"""
import re
from modern_inputs import verify_generation, fingerprint
from modern_glide3 import PROFILE


def check_collisions(sections, methods, control_sections, control_methods):
    ranges = [(base,base+size) for base,size in sections]
    for index,(start,end) in enumerate(ranges):
        if start >= end or end > 0x100000000:
            raise ValueError('Invalid experimental section extent')
        if any(start < b and a < end for a,b in ranges[:index]):
            raise ValueError('Experimental sections overlap')
        if any(start < b+size and b < end for b,size in control_sections):
            raise ValueError('Experimental and operational image sections overlap')
    if len(methods)!=len(set(methods)) or set(methods)&set(control_methods):
        raise ValueError('Experimental method/import token collision')
    if any(a <= method < b for a,b in ranges for method in methods
           if method >= PROFILE['importTokenBase']):
        raise ValueError('Import token collides with mapped image')


def control_layout(directory):
    verify_generation(directory)
    source=(directory/'nfs3hp.cpp').read_text()
    constructor=next(line for line in source.splitlines() if ':   WinApplication(appName,' in line)
    sections=[(int(base,16),int(size)) for base,size in
        re.findall(r'\{\s*(?:[\w:]+),\s*(0x[0-9a-f]+),\s*(\d+)\s*\}',constructor)]
    methods=[int(s,16) for s in re.findall(r'registerMethod\((0x[0-9a-f]+),',source)]
    if len(sections)<20 or not methods:
        raise ValueError('Cannot establish operational image/method layout')
    return sections,methods


def emit(out, app, report, control):
    base=PROFILE['guestBase']
    sections=[(address,length) for _,address,length,_,_,_ in app.sections]
    methods=[s.get_entry_point() for s in app.subroutines]
    imports=[(dll.decode(),name.decode(),address) for dll,entries in app.dll_imports for name,address in entries]
    control_sections,control_methods=control_layout(control)
    check_collisions(sections,methods+[a for _,_,a in imports],control_sections,control_methods)
    lines=['// Generated isolated bindings. Never stage as the game.','#pragma once',
           'namespace driver_probe {', 'inline std::vector<win32::Section> sections() { return {',
           '{nullptr,0x400000,4096},']
    # Reserve operational image extents without loading/executing any game bytes.
    # Heap allocation starts after the union, not inside a future DLL slot.
    for address,length in control_sections:
        lines.append('{nullptr,0x%x,%d},'%(address,length))
    for data,address,length,name,_,_ in app.sections:
        pointer=f'modern_glide3_thrash::s_{name.decode()}Segment' if data else 'nullptr'
        lines.append('{%s,0x%x,%d},'%(pointer,address,length))
    lines += ['}; }','inline void registerDriver(win32::WinApplication& app) {']
    for sub in app.subroutines:
        entry=sub.get_entry_point()
        lines.append('app.registerMethod(0x%x,{"modern_glide3_thrash::sub_%x",&modern_glide3_thrash::sub_%x});'%(entry,entry,entry))
    for dll,name,address in imports:
        function='&runtime'+name if dll=='kernel32' and name.startswith('Tls') else '&win32::'+dll+'::'+name
        lines.append('app.registerMethod(0x%x,{"%s!%s",&traceImport<%s>});'%(address,dll,name,function))
    lines += ['}', 'inline void checkImage(win32::WinApplication& app) {']
    # Compare all relocated HIGHLOW cells against the section bytes actually
    # emitted by the loader. This includes code/data pointer tables.
    # report contains read-only original relocation RVAs supplied by the caller.
    for rva in report['relocationRVAs']:
        address=base+rva
        lines.append('NFS2_ASSERT(app.getMemory<x86::reg32>(0x%x)==0x%x);'%(address,app.get_dword(address)))
    for slot,name in report['importSlotsRVA'].items():
        dll,symbol=name.split('!')
        address=next(address for module,s,address in imports if module==dll[:-4].lower() and s==symbol)
        lines.append('NFS2_ASSERT(app.getMemory<x86::reg32>(0x%x)==0x%x);'%(base+int(slot,16),address))
    lines += ['}', 'struct Contract { const char* name; const char* parameters; unsigned count; };',
              'inline constexpr Contract contracts[] = {']
    for row in report['glide3']:
        params=row['signature']['parameters']
        lines.append('{"%s","%s",%d},'%(row['name'],''.join(params),len(params)))
    implemented={'_grGlideInit@0':'glideInit','_grGlideShutdown@0':'glideShutdown',
        '_grErrorSetCallback@4':'glideErrorCallback','_grGet@12':'glideGet','_grSstSelect@4':'glideSelect',
        '_grGetString@4':'glideGetString',
        '_grTexMinAddress@4':'glideTexMin','_grTexMaxAddress@4':'glideTexMax',
        '_grTexCalcMemRequired@16':'glideTexSize','_grQueryResolutions@8':'glideResolutions',
        '_grSstWinOpen@28':'glideOpen','_grSstWinClose@4':'glideClose'}
    implemented.update({
        '_grLfbLock@24':'draw_grLfbLock',
        '_grLfbUnlock@8':'draw_grLfbUnlock',
        '_grFinish@0':'draw_grFinish',
        '_grFogColorValue@4':'draw_grFogColorValue',
        '_grFogTable@4':'draw_grFogTable',
        '_guGammaCorrectionRGB@12':'draw_guGammaCorrectionRGB',
        '_grBufferSwap@4':'draw_grBufferSwap',
        '_grChromakeyValue@4':'draw_grChromakeyValue',
        '_grAlphaTestReferenceValue@4':'draw_grAlphaTestReferenceValue',
        '_grRenderBuffer@4':'draw_grRenderBuffer',
        '_grBufferClear@12':'draw_grBufferClear',
        '_grClipWindow@16':'draw_grClipWindow',
        '_grColorCombine@20':'draw_grColorCombine',
        '_grAlphaCombine@20':'draw_grAlphaCombine',
        '_grAlphaBlendFunction@16':'draw_grAlphaBlendFunction',
        '_grCullMode@4':'draw_grCullMode',
        '_grTexFilterMode@12':'draw_grTexFilterMode',
        '_grDitherMode@4':'draw_grDitherMode',
        '_grChromakeyMode@4':'draw_grChromakeyMode',
        '_grAlphaTestFunction@4':'draw_grAlphaTestFunction',
        '_grDepthBufferMode@4':'draw_grDepthBufferMode',
        '_grDepthBufferFunction@4':'draw_grDepthBufferFunction',
        '_grDepthMask@4':'draw_grDepthMask',
        '_grFogMode@4':'draw_grFogMode',
        '_grDrawTriangle@12':'draw_grDrawTriangle',
        '_grDrawLine@8':'draw_grDrawLine',
        '_grDepthBiasLevel@4':'draw_grDepthBiasLevel',
        '_grTexMipMapMode@12':'draw_grTexMipMapMode',
        '_grTexCombine@28':'draw_grTexCombine',
        '_grTexSource@16':'draw_grTexSource',
        '_grTexClampMode@12':'draw_grTexClampMode',
        '_grTexLodBiasValue@8':'draw_grTexLodBiasValue',
        '_grEnable@4':'draw_grEnable',
        '_grDisable@4':'draw_grDisable',
        '_grTexDownloadMipMapLevelPartial@40':'draw_grTexDownloadMipMapLevelPartial',
        '_grVertexLayout@12':'draw_grVertexLayout',
        '_grCoordinateSpace@4':'draw_grCoordinateSpace',
    })
    lines+=['};','inline void registerGlideContracts(win32::Library& library) {']
    for index,row in enumerate(report['glide3']):
        if row['name'] in implemented:
            function=implemented[row['name']]
            lines.append('library.registerSymbol("%s",&glideDispatch<&%s>);'%(row['name'],function))
        else:
            lines.append('library.registerSymbol("%s",&failGlide<%d>);'%(row['name'],index))
    lines+=['}', '}']
    (out/'src'/PROFILE['owner']/'disassembly'/'harness_bindings.h').write_text('\n'.join(lines)+'\n')
    return {'controlGeneration':str(control),'controlManifest':fingerprint(control/'generation-info.json'),
            'operationalSectionCount':len(control_sections),
            'operationalImageEnd':hex(max(a+s for a,s in control_sections)),
            'driverSections':[[hex(a),s] for a,s in sections],
            'importTokenBase':hex(PROFILE['importTokenBase']),
            'result':'No static image/method/import collisions; combined images must be mapped before heap creation, never hot-loaded over an existing heap'}
