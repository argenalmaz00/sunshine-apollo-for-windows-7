#!/usr/bin/env python3
import io, os, pathlib, re, subprocess, sys, tarfile, urllib.request
BASE='https://repo.msys2.org/mingw/mingw64/'
ROOT=pathlib.Path('/opt/msys64')
requested=sys.argv[1:]
data=urllib.request.urlopen(BASE+'mingw64.db',timeout=60).read()
if data[:4].hex() == '28b52ffd':
  data=subprocess.run(['zstd','-dc'],input=data,stdout=subprocess.PIPE,check=True).stdout
packages={}; provides={}
with tarfile.open(fileobj=io.BytesIO(data),mode='r:*') as db:
  for m in db.getmembers():
    if not m.name.endswith('/desc'): continue
    lines=db.extractfile(m).read().decode().splitlines(); fields={}; key=None
    for line in lines:
      if line.startswith('%') and line.endswith('%'): key=line.strip('%'); fields[key]=[]
      elif line and key: fields[key].append(line)
    name=fields['NAME'][0]; packages[name]=fields
    for p in fields.get('PROVIDES',[]): provides[re.split(r'[<>=]',p)[0]]=name
resolved=set(); visiting=set()
def add(name):
  name=re.split(r'[<>=]',name)[0]
  if name not in packages: name=provides.get(name,name)
  if name in resolved or name in visiting: return
  if name not in packages:
    # MSYS runtime-only dependencies are unnecessary for native mingw executables.
    if name.startswith('mingw-w64-x86_64-'): raise SystemExit('missing package '+name)
    return
  visiting.add(name)
  for d in packages[name].get('DEPENDS',[]): add(d)
  visiting.remove(name); resolved.add(name)
for p in requested: add(p)
ROOT.mkdir(parents=True,exist_ok=True)
for name in sorted(resolved):
  filename=packages[name]['FILENAME'][0]; url=BASE+filename
  print('install',name,filename,flush=True)
  target=pathlib.Path('/tmp')/filename
  urllib.request.urlretrieve(url,target)
  subprocess.run(['tar','--zstd','-xf',str(target),'-C',str(ROOT)],check=True)
  target.unlink()
