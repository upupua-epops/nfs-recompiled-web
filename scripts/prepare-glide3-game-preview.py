#!/usr/bin/env python3
"""Create a separate, reproducible game constructor/resource overlay. Never run NFS."""
import argparse
import json
import re
from pathlib import Path
import shutil
from modern_inputs import fingerprint, require_ignored_destination, verify_generation
from modern_glide3 import verify_generation as verify_driver

ROOT=Path(__file__).resolve().parents[1]

def adapt_constructor(source):
    lines=source.splitlines(keepends=True)
    candidates=[i for i,line in enumerate(lines) if ':   WinApplication(appName,' in line]
    if len(candidates)!=1:raise ValueError('Expected one verified Application constructor')
    i=candidates[0];line=lines[i]
    prefix='    :   WinApplication(appName, 0x401000, '
    if not line.startswith(prefix) or not line.endswith(' })\n'):raise ValueError('Constructor layout changed')
    sections=line[len(prefix):-2].strip()
    lines[i]=prefix+'glide3GameSections('+sections+'))\n'
    return '#include "game_image_sections.h"\n'+''.join(lines)

def adapt_movie_trace(source):
    signature='void Application::sub_4fdc90(WinApplication* app, x86::CPU& cpu)\n{\n'
    if source.count(signature)!=1:raise ValueError('Expected one verified native movie blit function')
    return '#include "movie_blit_trace.h"\n'+source.replace(signature,signature+'    Glide3MovieBlitTrace imageTrace(app,cpu);\n',1)

def adapt_race_clock(source,part):
    """Passive preview-only observers at pinned native consumers, never CPU writes."""
    if part==30:
        entry='void Application::sub_4c4e40(WinApplication* app, x86::CPU& cpu)\n{\n'
        step='    // 004c4aa2  e859930000             -call 0x4cde00\n'
        if source.count(entry)!=1 or source.count(step)!=1:raise ValueError('Native race observer anchors changed')
        source=source.replace(entry,entry+'    glide3_race::Scope raceClockScope;\n',1)
        update='void Application::sub_4c48d0(WinApplication* app, x86::CPU& cpu)\n{\n'
        if source.count(update)!=1:raise ValueError('Native world-update timing anchor changed')
        source=source.replace(update,update+'    glide3_race::UpdateScope worldElapsedScope;\n',1)
        cap='    // 004c4eea  a1acc47900             -mov eax, dword ptr [0x79c4ac]\n'
        if source.count(cap)!=1:raise ValueError('Native >16 input-resync anchor changed')
        source=source.replace(cap,'    glide3_race::inputResync(app);\n'+cap,1)
        source=source.replace(step,'    glide3_race::sample(app,true);\n'+step,1)
        # A short pause can block between two presentations. Observe its
        # actual native flag stores, not just a later frame or a long gap.
        stores=r'(    // ([0-9a-f]{8})[^\n]+-mov dword ptr \[0x7d36a[08]\], [^\n]+\n    app->getMemory<[^\n]+\n)'
        matched=list(re.finditer(stores,source))
        expected={'004c4615','004c461b','004c4774','004c477a','004c4c31','004c4c78',
                  '004c4cb3','004c4d02','004c4d44','004c4dbe','004c4f63','004c4f7e','004c542e'}
        if {m[2] for m in matched}!=expected:raise ValueError('Native pause flag writers changed')
        source=re.sub(stores,lambda m:m[1]+'    glide3_race::sample(app,false);\n',source)
    elif part==22:
        anchor='    // 00483274  ff353c1b7900           -push dword ptr [0x791b3c]\n'
        if source.count(anchor)!=1:raise ValueError('Native HUD clock consumer changed')
        source=source.replace(anchor,'    glide3_race::hud(app,cpu.edi,cpu.eax);\n'+anchor,1)
    else:raise ValueError('Unsupported race clock translation part')
    return '#include "race_clock_bridge.h"\n'+source

def adapt_visibility_audit(source):
    # Reuse three established native semantic boundaries, without enabling the
    # old eight-point trace or changing a guest instruction/branch/register.
    for pc,raw in ((0x41cdc0,'51'),(0x41ceb5,'6bc00c'),(0x41cf47,'0f8428020000')):
        anchor=re.compile(r'(?m)^    // %08x  %s +[^\n]+\n'%(pc,raw))
        if len(anchor.findall(source))!=1:raise ValueError('Native visibility audit boundary changed: %x'%pc)
        source=anchor.sub(lambda m:'    glide3_race::observeVisibility(app,cpu,0x%x);\n'%pc+m[0],source)
    entry='void Application::sub_41cdc0(WinApplication* app, x86::CPU& cpu)\n{\n'
    if source.count(entry)!=1:raise ValueError('Native block pipeline scope changed')
    source=source.replace(entry,entry+'    glide3_race::NativeBlockScope nativeBlockScope;\n',1)
    return '#include "race_clock_bridge.h"\n'+source

def adapt_cost_audit(source,part):
    """Passive provenance through the original sorted linked-node dispatcher.

    No data is written to guest nodes. Strip the marked added lines/blocks to
    recover the input exactly. A missing/changed anchor stops generation.
    """
    def before(pc,raw,text):
        nonlocal source
        pattern=re.compile(r'(?m)^    // %08x  %s +[^\n]+\n'%(pc,raw))
        if len(pattern.findall(source))!=1:raise ValueError('Native cost anchor changed: %x'%pc)
        source=pattern.sub(lambda m:text+m[0],source)
    if part==4:
        signature='void Application::sub_41b9b0(WinApplication* app, x86::CPU& cpu)\n{\n'
        if source.count(signature)!=1:raise ValueError('Track producer boundary changed')
        source=source.replace(signature,signature+'    driver_glide3::cost::Producer trackCost; // cost-audit\n')
        # Exclude the preceding vehicle-update loop (0x41ba67..0x41ba92).
        before(0x41ba94,'a130d85d00','    trackCost.activate(1,app->getMemory<uint32_t>(0x5dd830)); // cost-audit\n')
    elif part==29:
        signature='void Application::sub_4bbba0(WinApplication* app, x86::CPU& cpu)\n{\n'
        if source.count(signature)!=1:raise ValueError('Vehicle producer boundary changed')
        source=source.replace(signature,signature+'    driver_glide3::cost::Producer vehicleCost(2,app->getMemory<uint32_t>(0x5dd830)); // cost-audit\n')
        # The following 0x4c9f70 walks a separate effects pool, not the car
        # selection/emission loop. Do not classify its nodes as vehicles.
        before(0x4bbcd8,'89f0','    vehicleCost.finish(); // cost-audit\n')
    elif part==28:
        # Native local list lifecycle: begin49c410 -> geometry -> close49c470,
        # then its exact local pair is passed to49c420. These direct vehicle
        # lists bypass the global queue-tag writers. No generic fallback.
        for pc,raw in ((0x4b9d48,'e8d326feff'),(0x4ba301,'e81a21feff'),(0x4bb5c2,'e8590efeff')):
            pattern=re.compile(r'(?m)(    // %08x  %s +[^\n]+\n    cpu.esp -= 4;\n    sub_49c420\(app, cpu\);\n    if \(cpu.terminate\) return;\n)'%(pc,raw))
            if len(pattern.findall(source))!=1:raise ValueError('Direct vehicle list consumer changed: %x'%pc)
            source=pattern.sub(lambda m:'    { // cost-audit-begin\n    driver_glide3::cost::DirectScope directCost; // cost-audit\n'+m[0]+'    } // cost-audit-end\n',source)
    elif part==30:
        before(0x4c74a0,'8b3a','    driver_glide3::cost::queue(cpu.edx); // cost-audit\n')
        signature='void Application::sub_4c7610(WinApplication* app, x86::CPU& cpu)\n{\n'
        if source.count(signature)!=1:raise ValueError('Direct queue boundary changed')
        source=source.replace(signature,signature+'    driver_glide3::cost::queue(cpu.eax); // cost-audit\n')
    elif part==31:
        before(0x4c77bc,'8b02','    driver_glide3::cost::queue(cpu.edx); // cost-audit\n')
    elif part==8:
        before(0x434979,'ff9280075f00','    { // cost-audit-begin\n    driver_glide3::cost::Emission nodeCost(cpu.eax); // cost-audit\n')
        end='    if (cpu.terminate) return;\n    // 0043497f'
        if source.count(end)!=1:raise ValueError('Sorted node dispatch return changed')
        source=source.replace(end,'    if (cpu.terminate) return;\n    } // cost-audit-end\n    // 0043497f',1)
    else:raise ValueError('Unsupported cost audit translation part')
    return '#include "cost_audit.h" // cost-audit\n'+source

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--game-generation',type=Path,required=True)
    p.add_argument('--driver-generation',type=Path,required=True)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--output-data',type=Path,required=True)
    p.add_argument('--driver-resources',type=Path,
        help='Extracted Modern Patch drivers/nglide directory')
    p.add_argument('--reuse-data',action='store_true',help='Read-only reuse of an already prepared temporary-session resource layer')
    a=p.parse_args();game=a.game_generation.resolve();driver=a.driver_generation.resolve()
    info=verify_generation(game);verify_driver(driver)
    out=require_ignored_destination(a.output);data=a.output_data.resolve() if a.reuse_data else require_ignored_destination(a.output_data)
    if a.reuse_data:
        if not data.is_relative_to(ROOT/'local') or 'ThrashDriver=nglide' not in (data/'nfs3.ini').read_text():raise ValueError('Not a derived Glide3 preview resource layer')
        driver_info=json.loads((driver/'generation-info.json').read_text())
        if fingerprint(data/'drivers/nglide/voodoo2a.dll')!=driver_info['input']:raise ValueError('Preview driver resources changed')
    # Real resources are copied to a derived staging directory, never rewritten.
    src=game/'nfs3hp.cpp';before=fingerprint(src)
    adapted=adapt_constructor(src.read_text())
    shutil.copytree(game,out);(out/'nfs3hp.cpp').write_text(adapted)
    info['files']['nfs3hp.cpp']=fingerprint(out/'nfs3hp.cpp')
    movie='nfs3hp.45.cpp';(out/movie).write_text(adapt_movie_trace((game/movie).read_text()))
    info['files'][movie]=fingerprint(out/movie)
    for part in (22,30):
        name=f'nfs3hp.{part}.cpp'
        (out/name).write_text(adapt_race_clock((game/name).read_text(),part))
        info['files'][name]=fingerprint(out/name)
    view='nfs3hp.4.cpp'
    (out/view).write_text(adapt_visibility_audit((game/view).read_text()))
    info['files'][view]=fingerprint(out/view)
    for part in (4,8,28,29,30,31):
        name=f'nfs3hp.{part}.cpp'
        (out/name).write_text(adapt_cost_audit((out/name).read_text(),part))
        info['files'][name]=fingerprint(out/name)
    (out/'generation-info.json').write_text(json.dumps(info,indent=2)+'\n')
    integration={'scope':'Opt-in game preview; copied source/resources, temporary MEMFS only',
        'gameGeneration':str(game),'gameManifest':fingerprint(game/'generation-info.json'),
        'driverGeneration':str(driver),'driverManifest':fingerprint(driver/'generation-info.json'),
        'adapter':fingerprint(Path(__file__)),'constructorBefore':before,'constructorAfter':info['files']['nfs3hp.cpp']}
    (out/'glide3-integration.json').write_text(json.dumps(integration,indent=2)+'\n')
    if not a.reuse_data:
        shutil.copytree(a.data,data)
        ini=data/'nfs3.ini';text=ini.read_text();assert text.count('ThrashDriver=webglide2')==1
        ini.write_text(text.replace('ThrashDriver=webglide2','ThrashDriver=nglide'))
        reference=a.driver_resources or ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide'
        driver_info=json.loads((driver/'generation-info.json').read_text())
        if fingerprint(reference/'voodoo2a.dll')!=driver_info['input']:raise ValueError('Glide3 resource does not match the translated driver')
        shutil.copytree(reference,data/'drivers/nglide')
    assert fingerprint(src)==before
    print('GLIDE3-GAME-PREPARED:',out,data,'no persistent storage mounted; no game executed')

if __name__=='__main__':main()
