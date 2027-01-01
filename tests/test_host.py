import sys
import os
from pathlib import Path
import shutil
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]
SDK = Path(os.environ.get('CFW_SDK', ROOT.parent / 'cic-plugin-framework/out/sdk')).resolve()
CFW = ['-isystem', str(SDK / 'include'), '-DLV_CONF_INCLUDE_SIMPLE']

class CoreTests(unittest.TestCase):
    def test_engines(self):
        exe=ROOT/'out/host/test_engines.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude',
                        *CFW,'tests/test_engines.c','tests/fake_cfw.c','src/core.c','src/check.c','src/profile.c','-lm','-o',str(exe)],
                       cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_tda_check(self):
        exe=ROOT/'out/host/test_tda_check.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude',
                        'tests/test_tda_check.c','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_control(self):
        exe=ROOT/'out/host/test_control.exe';exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-pedantic','-Wall','-Wextra','-Werror','-Iinclude',
                        'tests/test_control.c','src/control.c','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_main(self):
        exe=ROOT/'out/host/test_main.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=gnu99','-Wall','-Wextra','-Werror','-Iinclude',*CFW,'tests/test_main.c','src/main.c','src/i18n.c',
                        'src/link.c','src/place.c','src/screens.c','src/storage.c','src/client.c','src/control.c','src/core.c','src/check.c','src/timer.c','src/watch.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_launch(self):
        exe=ROOT/'out/host/test_launch.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=gnu99','-Wall','-Wextra','-Werror','-Iinclude',*CFW,'tests/test_launch.c','src/main.c','src/i18n.c',
                        'src/link.c','src/place.c','src/screens.c','src/storage.c','src/client.c','src/control.c','src/core.c','src/check.c','src/timer.c','src/watch.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_check(self):
        exe=ROOT/'out/host/test_check.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude','tests/test_check.c','src/check.c',
                        'src/core.c','-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_tyres(self):
        exe=ROOT/'out/host/test_tyres.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude','tests/test_tyres.c','src/tyres.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_dyn(self):
        exe=ROOT/'out/host/test_dyn.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude','tests/test_dyn.c','src/dyn.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_fault_detail(self):
        sys.path.insert(0,str(ROOT/'tools'))
        from verify_package import catalog_files
        (ROOT/'out/assets').mkdir(parents=True,exist_ok=True);(ROOT/'out/host').mkdir(parents=True,exist_ok=True)
        for name,path in catalog_files().items():
            if name.startswith('detail-'):(ROOT/'out/assets'/name).write_bytes(path.read_bytes())
        exe=ROOT/'out/host/test_fault_detail.exe'
        subprocess.run(['gcc','-std=gnu99','-Wall','-Wextra','-Werror','-Iinclude',*CFW,'tests/test_fault_detail.c','src/faults/catalog.c',
                        'src/faults/proto.c','tests/fake_cfw.c',*([] if os.name=='nt' else ['-lpthread']),'-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_gear(self):
        exe=ROOT/'out/host/test_gear.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude','tests/test_gear.c','src/gear.c','src/core.c','src/check.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_place(self):
        exe=ROOT/'out/host/test_place.exe'
        exe.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Iinclude','tests/test_place.c','src/place.c',
                        '-lm','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_profile_storage(self):
        out = ROOT / 'out/host'
        out.mkdir(parents=True, exist_ok=True)
        for name in ('data', 'usb'):
            shutil.rmtree(out/name, ignore_errors=True)
            (out/name).mkdir()
        exe = out / ('test_profile_storage.exe' if os.name == 'nt' else 'test_profile_storage')
        subprocess.run(['gcc', '-std=c99', '-Wall', '-Wextra', '-Werror', '-Iinclude', *CFW,
                        'tests/test_profile_storage.c', 'tests/fake_cfw.c', 'src/core.c','src/check.c', 'src/profile.c',
                        'src/screens.c', 'src/storage.c', '-lm', '-o', str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_watch(self):
        out = ROOT / 'out/host'
        out.mkdir(parents=True, exist_ok=True)
        exe = out / ('test_watch.exe' if os.name == 'nt' else 'test_watch')
        subprocess.run(['gcc', '-std=c99', '-pedantic', '-Wall', '-Wextra', '-Werror', '-Iinclude', 'tests/test_watch.c',
                        'src/core.c','src/check.c', 'src/watch.c', 'src/timer.c', 'src/i18n.c', '-lm', '-o', str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],cwd=ROOT,check=True)

    def test_core(self):
        out = ROOT / 'out/host'
        out.mkdir(parents=True, exist_ok=True)
        exe = out / ('test_core.exe' if os.name == 'nt' else 'test_core')
        subprocess.run(['gcc', '-std=c99', '-pedantic', '-Wall', '-Wextra', '-Werror',
                        '-Iinclude', 'tests/test_core.c', 'src/core.c','src/check.c', '-lm', '-o', str(exe)],
                       cwd=ROOT, check=True)
        subprocess.run([str(exe)], cwd=ROOT, check=True)

if __name__ == '__main__':
    unittest.main()
