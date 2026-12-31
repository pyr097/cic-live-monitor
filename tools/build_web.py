"""Build the preview of the web editor: the graphic view of the app as WebAssembly, in web/wasm/.

  python tools/build_web.py           needs Docker and the CFW SDK (--sdk or CFW_SDK)
  python tools/build_web.py --local   the same with an installed Emscripten instead of Docker
  python tools/build_web.py --pinned  the same with Docker and tools/lv_conf.h, without the CFW SDK (GitHub does this)
  python tools/build_web.py --app     list the files of the editor for the USB Suite, in web/app.json (not in Git)
  python tools/build_web.py --check   only tell whether web/wasm/ belongs to the present sources

GitHub builds the preview again for every change of the app, so the published editor always follows it. The copy in Git, with
the hash of what it was made from, is for working on the PC, and for GitHub when Docker Hub does not answer.
"""
import argparse
import hashlib
import io
import json
import os
import re
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tarfile
import urllib.request

ROOT=Path(__file__).resolve().parents[1]
LOCK=json.loads((ROOT/'dependencies.lock.json').read_text())
OUT=ROOT/'web/wasm'
APP=['src/ui.c','src/core.c','src/check.c','src/screens.c','src/timer.c','src/i18n.c','src/fonts/font16.c','src/fonts/font24.c','src/fonts/letters.c','src/fonts/font72.c','src/fonts/font100.c',
     'web/wasm/live.c']
HEADERS=['src/screens_ui.h','src/text.h','src/i18n_table.h','src/sport.h','src/slant.h','src/monitor_ui.h',
         'src/settings_ui.h','src/faults_ui.h','src/check_ui.h','src/extra_ui.h','src/tests_ui.h','src/overview_ui.h','src/corner.h','src/notice.h','src/car_art.h','include/n57/timer.h','include/n57/check.h','include/n57/faults.h','include/n57/ui.h','include/n57/i18n.h','include/n57/core.h','include/n57/screens.h']
EXPORTS=['open','text','text_size','load','line','reason','signals','key','unit','min','max','engine','language','page',
         'shown','first','drive','draw','pixels','grid']

def digest():
    """Hash of everything that decides the result. Line endings do not count."""
    h=hashlib.sha256()
    for name in APP+HEADERS:
        h.update(name.encode()+b'\0'+(ROOT/name).read_bytes().replace(b'\r\n',b'\n')+b'\0')
    h.update(json.dumps([LOCK['lvgl'],LOCK['emscripten'],EXPORTS],sort_keys=True).encode())
    return h.hexdigest()

def engines():
    """Signals of every engine ECU, for the editor. Boost and power are worked out, as in n57_available()."""
    found={}
    for entry in json.loads((ROOT/'profiles/ef/coverage.json').read_text(encoding='utf8')):
        ids=found.setdefault(entry['ecu'],set());ids.update(int(i) for i in entry.get('signals',{}) if int(i)<32 or int(i)==36)
        if {3,4}<=ids:ids.add(32)
        if {0,5}<=ids:ids.add(33)
        # Battery current, temperature and charging target (37-39) are in the profiles, not in the coverage index.
        profile=ROOT/'profiles/ef'/(entry['ecu']+'.profile')
        if profile.is_file():
            ids.update(int(l.split()[1]) for l in profile.read_text(encoding='ascii').splitlines()
                       if l.startswith('value ') and 37<=int(l.split()[1])<=39)
    lines=[json.dumps(k)+': '+json.dumps(sorted(v)) for k,v in sorted(found.items()) if v]
    return '{\n'+',\n'.join(lines)+'\n}\n'

def check():
    if (ROOT/'web/editor/engines.json').read_text()!=engines():return 'web/editor/engines.json is old: run python tools/build_web.py'
    built=json.loads((OUT/'build.json').read_text())
    if built['sources']!=digest():return 'web/wasm is older than the sources: run python tools/build_web.py'
    for name,wanted in built['files'].items():
        if hashlib.sha256((OUT/name).read_bytes().replace(b'\r\n',b'\n') if name.endswith('.mjs') else
                          (OUT/name).read_bytes()).hexdigest()!=wanted:return name+' is not the one that was built'
    return ''

def app():
    """What the BMW CIC USB Suite downloads to show the editor in its own window."""
    web=ROOT/'web'
    files=['editor.html',*(p.relative_to(web).as_posix() for p in sorted((web/'editor').iterdir()) if p.is_file()),
           'analyzer/dom.js','analyzer/i18n.js','analyzer/signals.js','wasm/live.mjs','wasm/live.wasm','wasm/LVGL-LICENCE.txt']
    listed=[{'path':f,'size':(web/f).stat().st_size,'sha256':hashlib.sha256((web/f).read_bytes()).hexdigest()} for f in files]
    (web/'app.json').write_text(json.dumps({'version':1,'files':listed},indent=1)+'\n',newline='\n')
    return listed

# The older Emscripten of --local asks Node for require() and __dirname, which an ES module does not have.
NODE=(b"if(globalThis.process?.versions?.node){const{createRequire}=await import('node:module');"
      b"globalThis.require??=createRequire(import.meta.url);globalThis.__dirname??=new URL('.',import.meta.url).pathname}\n")

FETCH=b'typeof fetch=="function"){return fetch('

PATH=b'filename=nodePath["normalize"](filename)'

def lvgl():
    """The pinned LVGL sources, in out/deps."""
    source=LOCK['lvgl']['source'];target=ROOT/'out/deps'/('lvgl-'+LOCK['lvgl']['upstream'][:7])
    if (target/'done').is_file():return target
    data=urllib.request.urlopen(source['url'],timeout=60).read()
    if hashlib.sha256(data).hexdigest()!=source['sha256']:raise ValueError('LVGL download SHA256 mismatch')
    with tarfile.open(fileobj=io.BytesIO(data),mode='r:gz') as tar:
        for member in tar:
            parts=PurePosixPath(member.name).parts[1:]
            if not member.isfile() or not parts or '..' in parts or not (parts[0]=='src' or parts==('lvgl.h',)):continue
            path=target.joinpath('lvgl',*parts);path.parent.mkdir(parents=True,exist_ok=True)
            path.write_bytes(tar.extractfile(member).read())
    (target/'done').write_text('')
    return target

def build(sdk,local=False):
    """sdk None: with tools/lv_conf.h, the copy of the one in the CFW SDK."""
    (ROOT/'web/editor/engines.json').write_text(engines(),newline='\n')
    if sdk is None:conf=(ROOT/'tools/lv_conf.h').read_bytes()
    else:
        from build import sdk_check
        conf=(sdk_check(sdk)[0]/'include/lv_conf.h').read_bytes()
        (ROOT/'tools/lv_conf.h').write_bytes(conf)
    deps=lvgl();work=ROOT/'out/wasm';work.mkdir(parents=True,exist_ok=True)
    flags='-Oz -DLV_CONF_INCLUDE_SIMPLE -I/app/include -I/conf -I/lvgl'
    script=f'''set -e
mkdir -p /tmp/o && cd /tmp/o
{{ find /lvgl/lvgl/src -name '*.c'; {' '.join('echo /app/'+p+';' for p in APP)} }} |
 xargs -P 6 -I{{}} sh -c 'emcc -std=gnu99 {flags} -c "$1" -o "$(echo "$1" | tr / _).o"' _ {{}}
emcc -Oz *.o -o /out/live.mjs -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web,node -sINITIAL_MEMORY=33554432 \\
 -sSTACK_SIZE=1048576 -sEXPORTED_FUNCTIONS={','.join('_live_'+e for e in EXPORTS)} -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString
'''
    config=work/'conf';config.mkdir(exist_ok=True)
    (config/'lv_conf.h').write_bytes(conf)
    mounts=[]
    for source,target in ((ROOT,'/app:ro'),(deps,'/lvgl:ro'),(config,'/conf:ro'),(work,'/out')):mounts+=['-v',f'{source}:{target}']
    if local: # the emcc of this computer, for where Docker is not available
        paths={'/tmp/o':work/'o','/app':ROOT,'/lvgl':deps,'/conf':config,'/out':work}
        # one pass, and only where a path starts: the folders of this computer hold these words too
        script=re.sub('(^|\\s|-I)('+'|'.join(paths)+')',lambda m:m[1]+str(paths[m[2]]),script,flags=re.M)
        script=script.replace('-sSTACK_SIZE=','-sTOTAL_STACK=') # its older name
        subprocess.run(['bash','-s'],input=script.encode(),check=True)
    else:
        subprocess.run(['docker','run','--rm','-i','--network','none',*mounts,LOCK['emscripten']['image'],'bash','-s'],
                       input=script.encode(),check=True)
    files={}
    for name in ('live.mjs','live.wasm'):
        data=(work/name).read_bytes()
        if local and name=='live.mjs': # the tests load it with Node, where fetch() cannot read a file
            assert FETCH in data and PATH in data
            data=data.replace(FETCH,b'typeof fetch=="function"&&!ENVIRONMENT_IS_NODE){return fetch(')
            data=NODE+data.replace(PATH,b'filename=filename.startsWith("file:")?new URL(filename):nodePath["normalize"](filename)')
        (OUT/name).write_bytes(data);files[name]=hashlib.sha256(data).hexdigest()
        print(name,len(data),'bytes')
    (OUT/'build.json').write_text(json.dumps({'sources':digest(),'files':files},indent=2)+'\n',newline='\n')

def main():
    p=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--check',action='store_true')
    p.add_argument('--app',action='store_true')
    p.add_argument('--sdk',default=os.environ.get('CFW_SDK',ROOT.parent/'cic-plugin-framework/out/sdk'))
    p.add_argument('--pinned',action='store_true',help='Use tools/lv_conf.h instead of the CFW SDK')
    p.add_argument('--local',action='store_true',help='Use the emcc of this computer instead of the Docker image')
    args=p.parse_args()
    if args.app:
        listed=app();print(len(listed),'files,',sum(f['size'] for f in listed),'bytes');return
    if args.check:sys.exit(check() or 0)
    build(None if args.pinned else args.sdk,args.local)

if __name__=='__main__':main()
