"""Build desktop distributions with the actual Base web assets and executable."""
import json, os, pathlib, shutil, subprocess, sys, tempfile
P=pathlib.Path
root=P(__file__).resolve().parent.parent
os.chdir(root)
windows=sys.platform=="win32"
mac=sys.platform=="darwin"
arch=__import__("platform").machine()
stage=root/"desktop-stage"
if stage.exists():shutil.rmtree(stage)
(stage/"rpi").mkdir(parents=True)
(stage/"build-rpi").mkdir()
(stage/"bin").mkdir()
for p in (root/"rpi").glob("*.py"):shutil.copy2(p,stage/"rpi")
shutil.copy2(root/"rpi/web.html",stage/"rpi")
shutil.copytree(root/"rpi/vendor/alphatab",stage/"rpi/vendor/alphatab")
commit=subprocess.check_output(["git","rev-parse","HEAD"],text=True).strip()
(stage/"rpi/build-info.json").write_text(json.dumps(dict(edition="Desktop "+sys.platform,version="portable-preview",commit=commit)))
for name in ("rpit3k.exe","rpit3k","rpit3k-daisysp.dll","librpit3k-daisysp.dylib"):
    p=root/"build-rpi"/name
    if p.is_file():shutil.copy2(p,stage/"build-rpi")
engine=stage/"build-rpi"/("rpit3k.exe" if windows else "rpit3k")
assert engine.is_file()
for name in ("ffmpeg","ffprobe"):
    p=shutil.which(name)
    if not p:raise RuntimeError("Missing "+name)
    if mac:
        # Bundle Homebrew's transitive dylibs with rewritten install names.
        # Do not claim a self-contained application without this step.
        shutil.copy2(p,stage/"bin"/name)
    else:shutil.copy2(p,stage/"bin"/(name+".exe"))
if mac:
    # dylibbundler copies and rewrites the dependency closure of each tool.
    subprocess.check_call(["brew","install","dylibbundler"])
    for name in ("ffmpeg","ffprobe"):
        subprocess.check_call(["dylibbundler","-od","-b","-x",str(stage/"bin"/name),"-d",str(stage/"bin"/"lib"),"-p","@executable_path/lib/"])
# Run the actual staged executable before freezing Python.
subprocess.check_call([str(engine),"--bypass","--verify"])
args=[sys.executable,"-m","PyInstaller","--noconfirm","--clean","--windowed","--onedir","--name","TON3K","--paths",str(root/"rpi"),"--hidden-import","desktop_ipc"]
for folder in ("rpi","build-rpi","bin"):
    args+=["--add-data",str(stage/folder)+os.pathsep+folder]
args+=[str(root/"desktop/ton3k.py")]
if mac:args[args.index("--name"):args.index("--name")]=["--osx-bundle-identifier","net.tinker.ton3k"]
subprocess.check_call(args)
# Test the frozen GUI, not merely the engine or Python source.
def smoke_test(executable):
    with tempfile.TemporaryDirectory(prefix="ton3k-smoke-") as td:
        data=P(td)/"data"
        try:
            subprocess.run([str(executable), "--smoke-test", "--data", str(data)],
                           check=True, timeout=90)
        finally:
            for log in ("desktop.log", "desktop-console.log"):
                p=data/log
                if p.exists(): print(p.read_text(encoding="utf-8", errors="replace"), flush=True)

out=root/"packages";out.mkdir(exist_ok=True)
if windows:
    smoke_test(root/"dist/TON3K/TON3K.exe")
    shutil.make_archive(str(out/"TON3K-Standalone-Windows-x64"),"zip",root/"dist","TON3K")
elif mac:
    app=root/"dist/TON3K.app"
    import plistlib
    plist=app/"Contents/Info.plist"
    info=plistlib.loads(plist.read_bytes())
    info["NSMicrophoneUsageDescription"]="TON3K processes your guitar input."
    plist.write_bytes(plistlib.dumps(info))
    subprocess.check_call(["codesign","--force","--deep","--sign","-",str(app)])
    smoke_test(app/"Contents/MacOS/TON3K")
    subprocess.check_call(["hdiutil","create","-volname","TON3K","-srcfolder",str(app),"-ov","-format","UDZO",str(out/("TON3K-Standalone-macOS-"+arch+".dmg"))])
else:raise RuntimeError("Unsupported platform")
