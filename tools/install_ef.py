"""Take the profiles that package_ef.py has checked into profiles/ef/, and compile them into profiles/ef.inc."""
from pathlib import Path
from series_ef import BASE, ROOT
import engines

OUT=ROOT/'profiles/ef'
for file in sorted((BASE/'profiles').glob('*.profile')):
    text=file.read_text(encoding='ascii')
    assert '\nverified 0\n' in text
    (OUT/file.name).write_text(text.replace('\nverified 0\n','\nverified 1\n'),encoding='ascii',newline='\n')
for name in ('coverage.json','inventario.csv'):(OUT/name).write_bytes((BASE/name).read_bytes().replace(b'\r\n',b'\n'))
engines.generate()
print(len(list(OUT.glob('*.profile'))),'profiles installed')
