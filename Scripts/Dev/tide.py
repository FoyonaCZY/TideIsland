"""Tide Island tools: build, test, photograph, check and package from any checkout.

Run through `Scripts\\Dev\\tide` from inside a checkout, or pass --root. Needs Python 3.10+ with Pillow.
Only processes started here are ever stopped.
"""
import argparse, ctypes, json, math, msvcrt, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

# Locks and the saves of checked games. Every checkout on this computer shares them, so agents queue instead of choking the machine.
HOME = Path(os.environ.get('TIDE_HOME') or Path(os.environ['LOCALAPPDATA']) / 'TideIslandDev')
ENGINE = Path(os.environ.get('TIDE_ENGINE', r'D:\Epic Games\UE_5.9\Engine'))
# Every game start asks UnrealBuildTool about platform SDKs and waits for whoever is compiling. The engine's own switch skips that.
os.environ.setdefault('UE_SKIP_UBT_SDK_SETUP', '1')
EXE_HOME = (HOME / 'exe_home').as_posix()      # packaged games that are checked keep their saves here, never in %LOCALAPPDATA%
EDITOR = ENGINE / 'Binaries/Win64/UnrealEditor.exe'
EDITOR_CMD = ENGINE / 'Binaries/Win64/UnrealEditor-Cmd.exe'
LOCKS = HOME / 'locks'
GPU_SLOTS = 2      # rendered game instances at the same time
CPU_SLOTS = 2      # NullRHI test runs at the same time
MAIN = bool(os.environ.get('TIDE_FIRST'))       # whoever merges and packages may go first


def free_ram_gb():
    class M(ctypes.Structure):
        _fields_ = [('l', ctypes.c_ulong), ('load', ctypes.c_ulong)] + [(n, ctypes.c_ulonglong) for n in
                    ('total', 'avail', 'tp', 'ap', 'tv', 'av', 'ae')]
    m = M(); m.l = ctypes.sizeof(M)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return min(m.avail, m.ap) / 2 ** 30      # memory that is free, and memory Windows may still promise to anybody


def compilers(bare):
    """How many compilers side by side. Each one asks for as much memory as the precompiled headers are big, so the number follows what is left."""
    each = 1.4
    return [f'-MaxParallelActions={max(2, min(6, int((free_ram_gb() - 2.5) / each)))}', '-UBADisableWaitOnMem', '-UBADisableRemote']


class Slot:
    """Cross-process semaphore built on byte locks, released by the OS if a process dies."""
    def __init__(self, name, count, need_ram=0.0):
        self.name, self.count, self.need = name, count, need_ram
    def __enter__(self):
        LOCKS.mkdir(parents=True, exist_ok=True)
        start = time.time(); told = False
        front = LOCKS / f'{self.name}.front'   # the main checkout goes first whenever a slot gets free
        while True:
            if MAIN: front.touch()
            elif front.exists() and time.time() - front.stat().st_mtime < 2.5:
                time.sleep(0.7); continue
            for i in range(self.count):
                f = open(LOCKS / f'{self.name}.{i}', 'a+b')
                try:
                    f.seek(0); msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                except OSError:
                    f.close(); continue
                if self.need and free_ram_gb() < self.need and time.time() - start < 240:
                    f.seek(0); msvcrt.locking(f.fileno(), msvcrt.LK_UNLCK, 1); f.close(); break
                self.f = f
                waited = time.time() - start
                if waited > 3: print(f'[tide] waited {waited:.0f}s for {self.name}')
                return self
            if not told and time.time() - start > 20:
                told = True; print(f'[tide] queued for {self.name}...', flush=True)
            time.sleep(0.7)
    def __exit__(self, *a):
        self.f.seek(0); msvcrt.locking(self.f.fileno(), msvcrt.LK_UNLCK, 1); self.f.close()


def run(cmd, timeout, env=None, cwd=None, stdout=None):
    p = subprocess.Popen(cmd, stdout=stdout or subprocess.DEVNULL, stderr=subprocess.STDOUT, env=env, cwd=cwd,
                         creationflags=0x00004000)  # below-normal priority keeps the desktop responsive
    try:
        return p.wait(timeout)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/PID', str(p.pid), '/T', '/F'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return 'TIMEOUT'


def find_root(arg):
    p = Path(arg).resolve() if arg else Path.cwd().resolve()
    for q in [p, *p.parents]:
        if (q / 'TideIsland.uproject').exists():
            return q
    sys.exit('No TideIsland.uproject above ' + str(p))


def tool_env(root, **more):
    env = dict(os.environ, **more)
    if (root / 'Tools/AutoSDK').exists(): env['UE_SDKS_ROOT'] = str(root / 'Tools/AutoSDK')     # otherwise the installed Visual Studio is used
    return env


def main_checkout(root):
    text = subprocess.run(['git', '-C', str(root), 'worktree', 'list', '--porcelain'], capture_output=True, text=True, encoding='utf-8').stdout
    return Path(text.splitlines()[0][len('worktree '):]) if text.startswith('worktree ') else sys.exit('This is not a git checkout')


def cmd_new(a, root):
    """An own checkout with an own branch, next to the main one: <project>-wt/<name>."""
    main_ = main_checkout(root); there = main_.parent / (main_.name + '-wt') / a.name.replace('/', '-')
    subprocess.run(['git', '-C', str(main_), 'fetch', '-q', 'origin'])
    if subprocess.run(['git', '-C', str(main_), 'worktree', 'add', '--no-track', '-b', a.name, str(there), a.base]).returncode: return 1
    if (main_ / 'Tools').exists(): subprocess.run(['cmd', '/c', 'mklink', '/J', str(there / 'Tools'), str((main_ / 'Tools').resolve())], stdout=subprocess.DEVNULL)
    print(f'NEW {there}  branch {a.name} from {a.base}'); return 0


def cmd_drop(a, root):
    """Removes such a checkout again. The branch stays. The link to Tools goes first, so nothing behind it is touched."""
    main_ = main_checkout(root); there = main_.parent / (main_.name + '-wt') / a.name.replace('/', '-')
    if not there.exists(): sys.exit(f'{there} is not there')
    if subprocess.run(['git', '-C', str(there), 'status', '--porcelain'], capture_output=True).stdout.strip(): sys.exit('There is work in it that is not committed')
    if (there / 'Tools').exists(): os.rmdir(there / 'Tools')
    return subprocess.run(['git', '-C', str(main_), 'worktree', 'remove', str(there)]).returncode


def cmd_build(a, root):
    log = root / 'Saved/Logs/tide_build.log'; log.parent.mkdir(parents=True, exist_ok=True)
    env = tool_env(root)
    t = time.time()
    with Slot("build", 1, 2.5):
        t0 = time.time()
        with open(log, 'wb') as out:
            rc = run(['cmd', '/c', str(ENGINE / 'Build/BatchFiles/Build.bat'), 'TideIslandEditor', 'Win64', 'Development',
                      f'-Project={root / "TideIsland.uproject"}', '-WaitMutex', *compilers(MAIN), '-NoHotReloadFromIDE'],
                     900, env=env, cwd=str(root), stdout=out)
    text = log.read_text(encoding='utf-8', errors='replace')
    bad = []
    for line in text.splitlines():
        if re.search(r'(error [A-Z]+\d+|: error|fatal error|error:|Error:|LINK : |unresolved external)', line):
            line = line.replace(str(root), '.').strip()
            if line not in bad: bad.append(line)
    warn = sorted({l.replace(str(root), '.').strip() for l in text.splitlines() if re.search(r'warning C\d+', l)})
    for l in bad[:a.lines]: print(l[:420])
    for l in warn[:6]: print('W', l[:300])
    ok = rc == 0
    print(f'BUILD {"OK" if ok else "FAILED"}  compile {time.time() - t0:.0f}s, total {time.time() - t:.0f}s')
    if not ok and not bad: print('\n'.join(text.splitlines()[-18:]))
    return 0 if ok else 1


def cmd_package(a, root):
    """A Windows package: the game is compiled in the build queue, cooking and packing need no compiler and run beside the others."""
    log = root / 'Saved/Logs' / f'tide_package_{a.config}.log'; log.parent.mkdir(parents=True, exist_ok=True)
    env = tool_env(root, TIDE_REVIEW='1' if a.review else '0'); t = time.time(); project = root / 'TideIsland.uproject'; place = 'Review' if a.review else a.config
    # The build tool does not notice that the switch for the checking tools has changed, so its memory of the last build has to go.
    stamp = root / 'Intermediate/Build/tide_review.txt'; want = '1' if a.review or a.config != 'Shipping' else '0'
    with Slot('build', 1, 2.5):
        if (stamp.read_text() if stamp.exists() else '') != want:
            for f in (root / 'Intermediate/Build/Win64/x64/TideIsland').glob('*/Makefile.bin'): f.unlink()
            stamp.parent.mkdir(parents=True, exist_ok=True); stamp.write_text(want)
        with open(log, 'wb') as out:
            rc = run(['cmd', '/c', str(ENGINE / 'Build/BatchFiles/Build.bat'), 'TideIsland', 'Win64', a.config, f'-Project={project}',
                      '-WaitMutex', *compilers(False), '-NoUBTMakefiles', '-NoHotReloadFromIDE'], 3000, env=env, cwd=str(root), stdout=out)
    print(f'compiled rc={rc} {time.time() - t:.0f}s', flush=True)
    if rc == 0:
        with Slot('cpu', CPU_SLOTS, 4.0):
            with open(log, 'ab') as out:
                # cmd drops the outer quotes when there is more than one quoted argument, so the whole line gets its own pair
                rc = run('cmd /s /c "' + subprocess.list2cmdline([str(ENGINE / 'Build/BatchFiles/RunUAT.bat'), 'BuildCookRun', f'-project={project}', '-noP4', '-unattended', '-utf8output',
                          '-platform=Win64', f'-clientconfig={a.config}', '-skipbuild', '-cook', '-stage', '-pak', '-archive',
                          f'-archivedirectory={root / "Builds" / place}', '-map=/Engine/Maps/Entry', '-nocompileeditor', '-nodebuginfo', '-distribution',
                          '-applocaldirectory=$(EngineDir)/Binaries/ThirdParty/AppLocalDependencies', '-additionalcookeroptions=-RenderOffscreen -d3d11 -NoLiveCoding']) + '"', 5400, env=env, cwd=str(root), stdout=out)
    text = log.read_text(encoding='utf-8', errors='replace').splitlines()
    if rc != 0:
        for l in [l for l in text if re.search(r'(rror:|rror C|ERROR|Unhandled|Missing)', l)][-14:]: print(l[:300])
        print('\n'.join(l[:240] for l in text[-12:]))
    here = root / 'Builds' / place / 'Windows'
    if rc == 0 and (root / 'Release').exists():
        shutil.copytree(root / 'Release', here, dirs_exist_ok=True); (here / 'Licenses').mkdir(exist_ok=True)
        shutil.copy2(root / 'Content/Fonts/ResourceHanRounded-OFL.txt', here / 'Licenses'); shutil.copy2(root / 'Content/Audio/README.md', here / 'Licenses/Sounds.md')
        for f in here.glob('Manifest_*.txt'): f.unlink()
    exe = root / 'Builds' / place / 'Windows/TideIsland.exe'; size = sum(f.stat().st_size for f in exe.parent.rglob('*') if f.is_file()) / 2 ** 20 if exe.exists() else 0
    if rc == 0 and a.config == 'Shipping':
        tools = 'TideMonkey='.encode('utf-16-le') in (exe.parent / 'TideIsland/Binaries/Win64/TideIsland-Win64-Shipping.exe').read_bytes()
        print('checking tools inside:', tools)
        if tools != a.review: print('WRONG: this is not the build that was asked for'); rc = 1
    print(f'PACKAGE rc={rc} {time.time() - t:.0f}s {exe if exe.exists() else "(no exe)"} {size:.0f} MB')
    return 0 if rc == 0 else 1


def game_args(root, log, res):
    x, y = res.split('x')
    return ['-RenderOffscreen', '-windowed', f'-ResX={x}', f'-ResY={y}', '-ForceRes', '-unattended', '-nosound', '-nosplash',
            '-NoLiveCoding', '-NoP4', '-NoCrashDialog', '-culture=en', f'-abslog={log}', '-d3d11', '-game']


def errors_in(log, limit=14):
    if not log.exists(): return ['(no log written)']
    out = []
    for l in log.read_text(encoding='utf-8', errors='replace').splitlines():
        if re.search(r'(Fatal error|Assertion failed|Unhandled Exception|LogTideIsland: Error|Missing glyph|Failed to compile Material|LogWindows: Error|Ensure condition)', l):
            l = re.sub(r'^\[[^\]]*\]\[[^\]]*\]', '', l)
            if l not in out: out.append(l[:300])
    return out[:limit]


def cmd_shoot(a, root):
    from PIL import Image
    spec_path = Path(a.spec)
    raw = json.loads(spec_path.read_text(encoding='utf-8-sig')) if spec_path.exists() else json.loads(a.spec)
    shots = raw if isinstance(raw, list) else raw['shots']
    out = Path(a.out).resolve() if a.out else root / 'Saved/Reel' / (spec_path.stem if spec_path.exists() else 'inline')
    if out.exists():
        for f in out.glob('*.png'): f.unlink()
    out.mkdir(parents=True, exist_ok=True)
    work = out / '_spec.json'
    work.write_text(json.dumps({'shots': shots}, ensure_ascii=False), encoding='utf-8')
    log = root / 'Saved/Logs' / f'reel_{out.name}.log'
    if log.exists(): log.unlink()
    with Slot('gpu', GPU_SLOTS, 3.2):
        t = time.time()
        # --exe: the same pictures from a packaged game
        start = [a.exe, '-UserDir=' + EXE_HOME, *[x for x in game_args(root, log, a.res) if x != '-game']] if a.exe else [str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, a.res)]
        rc = run([*start, f'-TideReel={work}', f'-TideReelOut={out}', '-UseFixedTimeStep', '-FPS=30'], a.timeout)
    took = time.time() - t
    for e in errors_in(log): print('!', e)
    singles, count = [], 0
    for s in shots:
        name = s['name']
        if int(s.get('frames', 1)) > 1:
            files = sorted(out.glob(f'{name}_[0-9][0-9][0-9].png'))
            count += len(files)
            if files:
                strip = make_strip([Image.open(f).convert('RGB') for f in files], s.get('crop'), int(s.get('cols', 4)), int(s.get('cell', 480)))
                target = out / f'{name}.strip.png'; strip.save(target)
                print(f'strip {target}  ({len(files)} frames)')
        elif (out / f'{name}.png').exists():
            count += 1; singles.append((name, out / f'{name}.png')); print('shot ', out / f'{name}.png')
        else: print('MISSING', name)
    if len(singles) > 1:
        sheet(singles, out / '_sheet.png'); print('sheet', out / '_sheet.png')
    if a.words and log.exists():
        seen = {}
        for line in log.read_text(encoding='utf-8', errors='replace').splitlines():
            m = re.search(r'WORDS (\S+) (\d+) \| (.*)', line)
            if m and int(m[2]) >= seen.get(m[1], (-1, ''))[0]: seen[m[1]] = (int(m[2]), m[3])
        for n, (c, t) in seen.items(): print(f'words {c:4d}  {n}' + (f'   {t}' if a.words > 1 else ''))
    print(f'SHOOT rc={rc} {count} images in {took:.0f}s')
    return 0 if count and rc == 0 else 1


def make_strip(ims, crop, cols, cell):
    from PIL import Image, ImageDraw
    if crop:
        w, h = ims[0].size
        box = (int(crop[0] * w), int(crop[1] * h), int(crop[2] * w), int(crop[3] * h))
        ims = [i.crop(box) for i in ims]
    w, h = ims[0].size; ch = round(cell * h / w)
    rows = math.ceil(len(ims) / cols)
    s = Image.new('RGB', (cols * (cell + 4), rows * (ch + 4)), (20, 30, 34))
    d = ImageDraw.Draw(s)
    for i, im in enumerate(ims):
        x, y = i % cols * (cell + 4), i // cols * (ch + 4)
        s.paste(im.resize((cell, ch), Image.Resampling.LANCZOS), (x, y)); d.text((x + 6, y + 4), str(i), fill=(255, 240, 120))
    return s


def sheet(items, target, cell=640, cols=3):
    from PIL import Image, ImageDraw
    cols = min(cols, len(items)); ims = [(n, Image.open(p).convert('RGB')) for n, p in items]
    ch = round(cell * ims[0][1].height / ims[0][1].width)
    s = Image.new('RGB', (cols * (cell + 6), math.ceil(len(ims) / cols) * (ch + 6)), (20, 30, 34)); d = ImageDraw.Draw(s)
    for i, (n, im) in enumerate(ims):
        x, y = i % cols * (cell + 6), i // cols * (ch + 6)
        s.paste(im.resize((cell, ch), Image.Resampling.LANCZOS), (x, y)); d.text((x + 8, y + 6), n, fill=(255, 240, 120))
    s.save(target)


def one_test(root, flt, tag, timeout):
    log = root / 'Saved/Logs' / f'tide_test_{tag}.log'
    if log.exists(): log.unlink()
    with Slot('cpu', CPU_SLOTS, 2.2):
        t = time.time()
        rc = run([str(EDITOR_CMD), str(root / 'TideIsland.uproject'), '-Unattended', '-NoP4', '-NoSplash', '-NullRHI', '-nosound',
                  '-NoLiveCoding', '-culture=en', f'-ExecCmds=Automation RunTests {flt};Quit', '-TestExit=Automation Test Queue Empty',
                  f'-abslog={log}'], timeout)
    text = log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''
    return rc, text, time.time() - t, log


SLOW_TESTS = ['LongRun120Days', 'CommunityManaged150Days', 'CommunityManaged90Days', 'PersonalStoriesManaged60Days', 'Managed30Days', 'CommunityAllEighteenPhases']


def cmd_test(a, root):
    """The default suite runs as two halves side by side, so a full check stays short."""
    from concurrent.futures import ThreadPoolExecutor
    jobs = [(a.filter, re.sub(r'\W+', '_', a.filter))]
    if a.filter == 'TideIsland.Simulation':
        names = sorted(set(re.findall(r'"TideIsland\.Simulation\.(\w+)"', '\n'.join(p.read_text(encoding='utf-8-sig') for p in (root / 'Source/TideIsland').glob('*Tests.cpp')))))
        order = [n for n in SLOW_TESTS if n in names] + [n for n in names if n not in SLOW_TESTS]
        halves = [order[0::2], order[1::2]]
        jobs = [('+'.join('TideIsland.Simulation.' + n for n in h), f'half{i}') for i, h in enumerate(halves) if h]
    start = time.time()
    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(lambda j: one_test(root, j[0], j[1], a.timeout), jobs))
    done, fails, shown = {}, [], 0
    for rc, text, took, log in results:
        for r, n in re.findall(r'Test Completed\. Result=\{(\w+)\} Name=\{([^}]*)\}', text):
            done[n] = r
        for l in text.splitlines():
            if ('LogAutomationController: Error' in l or 'LogTideIsland: Error' in l or 'Assertion failed' in l) and shown <= a.lines:
                print('!', re.sub(r'^\[[^\]]*\]\[[^\]]*\]', '', l)[:420]); shown += 1
        if 'Test Completed' not in text:
            print('\n'.join(errors_in(log)) or text[-1200:])
    fails = [n for n, r in done.items() if r != 'Success']
    rc = max(abs(r[0]) for r in results)
    print(f'TEST {len(done) - len(fails)}/{len(done)} passed rc={rc} {time.time() - start:.0f}s' + ('  FAILED: ' + ', '.join(fails) if fails else ''))
    return 0 if done and not fails and rc == 0 else 1


def saved_of(exe):
    """Where a packaged game keeps its things: next to itself, or with the user if it is a shipping build."""
    home = Path(exe).parents[0]
    # A shipping build would use the folder where the player's own games are. Checks get their own, see EXE_HOME.
    return Path(EXE_HOME) / 'Saved'


def cmd_verify(a, root):
    log = root / f"Saved/Logs/tide_{'newcomer' if a.newcomer else 'verify'}.log"
    if log.exists(): log.unlink()
    with Slot('gpu', GPU_SLOTS, 3.2):
        t = time.time()
        start = [a.exe, '-UserDir=' + EXE_HOME, *[x for x in game_args(root, log, a.res) if x != '-game']] if a.exe else [str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, a.res)]
        rc = run([*start, '-TideVerify', *(['-TideNewcomer', '-TideFilm', '-UseFixedTimeStep', '-FPS=30'] if a.newcomer else [])], a.timeout)
    report = (saved_of(a.exe) if a.exe else root / 'Saved') / ('QA/Newcomer.json' if a.newcomer else 'QA/Playtest.json')
    for e in errors_in(log): print('!', e)
    if a.newcomer:
        for l in (log.read_text(encoding='utf-8', errors='replace').splitlines() if log.exists() else []):
            if 'NEWCOMER' in l: print(l[l.index('NEWCOMER') + 9:])
    try:
        j = json.loads(report.read_text(encoding='utf-8-sig'))
        asserts = j.get('assertions', [])
        bad = [x for x in asserts if not x.get('passed')]
        for x in bad[:20]: print('FAILED', x.get('name'), '|', x.get('detail'))
        print(f'VERIFY {len(asserts) - len(bad)}/{len(asserts)} assertions rc={rc} {time.time() - t:.0f}s')
        return 0 if rc == 0 and not bad else 1
    except Exception as e:
        print('VERIFY no report', e, 'rc', rc); return 1


def cmd_py(a, root):
    """Run an editor Python script such as MakeMaterials inside the commandlet."""
    log = root / 'Saved/Logs' / f'tide_py_{a.script}.log'
    if log.exists(): log.unlink()
    env = tool_env(root, TIDE_ONLY=a.only or '')
    with Slot('gpu', GPU_SLOTS, 3.2):
        t = time.time()
        rc = run([str(EDITOR_CMD), str(root / 'TideIsland.uproject'), '-unattended', '-AllowCommandletRendering', '-RenderOffscreen', '-d3d11',
                  '-nop4', '-nosplash', '-noLiveCoding', '-nosound', '-run=pythonscript', f'-script={root / "Scripts" / (a.script + ".py")}',
                  f'-abslog={log}'], a.timeout, env=env)
    text = log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''
    seen = 0
    for l in text.splitlines():
        if re.search(r'TIDE_|Error:|Traceback|Failed to compile|error X\d+|LogPython: Error', l):
            print(re.sub(r'^\[[^\]]*\]\[[^\]]*\]', '', l)[:400]); seen += 1
            if seen > a.lines: break
    print(f'PY {a.script} rc={rc} {time.time() - t:.0f}s')
    return 0 if rc == 0 else 1


def cmd_perf(a, root):
    log = root / 'Saved/Logs/tide_perf.log'
    if log.exists(): log.unlink()
    with Slot('gpu', GPU_SLOTS, 3.2):
        start = [a.exe, '-UserDir=' + EXE_HOME, *[x for x in game_args(root, log, a.res) if x != '-game']] if a.exe else [str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, a.res)]
        rc = run([*start, f'-TidePerformance={a.frames}', *(['-TideUncapped'] if a.uncapped else []), *([f'-TideQuality={a.quality}'] if a.quality >= 0 else [])], 400)
    j = json.loads(((saved_of(a.exe) if a.exe else root / 'Saved') / 'QA/Performance.json').read_text(encoding='utf-8-sig'))
    f = lambda k: '%.2f/%.2f' % (j[k]['mean_ms'], j[k]['p95_ms'])
    print(f"PERF frame mean {j['mean_ms']:.2f} p95 {j['p95_ms']:.2f} p99 {j['p99_ms']:.2f} max {j['maximum_ms']:.1f} | game {f('game_thread_active')} render {f('render_thread_active')} rhi {f('rhi_thread_active')} gpu {f('gpu_frame')} (mean/p95 ms) rc={rc}")
    return 0


def log_of(root, seed): return root / f'Saved/Logs/tide_monkey_{seed}.log'


def cmd_monkey(a, root):
    """Somebody who presses anything, in any order. One run per seed, side by side as far as there is room."""
    from concurrent.futures import ThreadPoolExecutor
    def one(seed):
        log = root / f'Saved/Logs/tide_monkey_{seed}.log'
        if log.exists(): log.unlink()
        with Slot('gpu', GPU_SLOTS, 3.2):
            t = time.time(); start = [a.exe, '-UserDir=' + EXE_HOME, *[x for x in game_args(root, log, a.res) if x != '-game']] if a.exe else [str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, a.res)]
            rc = run([*start, '-TideVerify', f'-TideMonkey={seed}', f'-TideMonkeyLength={a.minutes * 60}', '-UseFixedTimeStep', '-FPS=20'], a.timeout)
        text = log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''
        lines = [re.sub(r'^\[[^\]]*\]\[[^\]]*\]', '', l)[:900] for l in text.splitlines() if 'MONKEY' in l]
        return seed, rc, time.time() - t, lines, errors_in(log)
    bad = 0
    with ThreadPoolExecutor(2) as pool:
        for seed, rc, took, lines, errors in pool.map(one, [int(x) for x in a.seeds.split(',')]):
            good = rc == 0 and (any(' fine after' in l for l in lines) or bool(a.exe) and not log_of(root, seed).exists() and took > a.minutes * 5); bad += not good  # a shipping build writes no log, its exit code has to do
            print(f'MONKEY seed {seed} {"ok" if good else "FAILED"} rc={rc} {took:.0f}s'); print('\n'.join('  ' + l for l in (lines[-1:] if good else lines[-34:])))
            for e in errors[:6]: print('  !', e)
    return 1 if bad else 0


def cmd_tryout(a, root):
    """The real game, no script: types a name with keys, plays a little, saves, loads, compares."""
    log = root / 'Saved/Logs/tide_tryout.log'
    if log.exists(): log.unlink()
    with Slot('gpu', GPU_SLOTS, 3.2):
        rc = run([str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, '1280x720'), '-TideTryout'], 300)
    text = log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''
    for l in text.splitlines():
        if 'TRYOUT' in l: print(re.sub(r'^.*?TRYOUT', 'TRYOUT', l)[:400])
    for e in errors_in(log)[:6]: print('  !', e)
    print('rc', rc); return 0 if rc == 0 and 'TRYOUT PASSED' in text else 1


def cmd_art(a, root):
    log = root / 'Saved/Logs' / f'tide_art_{a.mode}.log'
    with Slot('gpu', GPU_SLOTS, 3.2):
        rc = run([str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, '800x600'), f'-TideCapture={a.mode}'], 600)
    print('ART', a.mode, 'rc', rc)
    if a.mode == 'Art': subprocess.run([sys.executable, str(root / 'Scripts/AssembleArt.py')], check=False)
    return 0


def cmd_sprites(a, root):
    """Render a gameplay module's item models and assemble Content/Island/<Module>.png (8 columns, 192 px)."""
    from PIL import Image
    bake = root / 'Saved/ArtBake'; bake.mkdir(parents=True, exist_ok=True)
    for f in bake.glob(f'{a.module}_*.png'): f.unlink()
    log = root / 'Saved/Logs' / f'tide_sprites_{a.module}.log'
    if log.exists(): log.unlink()
    with Slot('gpu', GPU_SLOTS, 3.2):
        rc = run([str(EDITOR), str(root / 'TideIsland.uproject'), *game_args(root, log, '800x600'), f'-TideCapture=Sprites:{a.module}'], 400)
    for e in errors_in(log): print('!', e)
    files = sorted(bake.glob(f'{a.module}_*.png'), key=lambda f: int(f.stem.split('_')[-1]))
    if not files: print('SPRITES none rendered rc', rc); return 1
    rows = math.ceil(len(files) / 8)
    atlas = Image.new('RGBA', (8 * 192, rows * 192)); demo = Image.new('RGB', atlas.size, (255, 244, 216))
    for i, f in enumerate(files):
        im = Image.open(f).convert('RGBA'); box = im.getchannel('A').getbbox()
        if not box: print('! empty sprite', i); continue
        im = im.crop(box); k = min(172 / im.width, 172 / im.height)
        im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.Resampling.LANCZOS)
        x, y = i % 8 * 192 + (192 - im.width) // 2, i // 8 * 192 + (192 - im.height) // 2
        atlas.alpha_composite(im, (x, y)); demo.paste(im, (x, y), im)
    out = root / 'Content/Island' / f'{a.module}.png'; atlas.save(out, optimize=True); demo.save(bake / f'{a.module}_sheet.png')
    print(f'SPRITES {len(files)} -> {out}  preview {bake / (a.module + "_sheet.png")}')
    return 0


def cmd_type(a, root):
    return subprocess.run([sys.executable, str(root / 'Scripts/Typeset.py')]).returncode


def cmd_strings(a, root):
    """Print every player-visible Chinese literal with file:line, for copy review."""
    src = root / 'Source/TideIsland'
    files = [src / f for f in a.files] if a.files else sorted([*src.glob('*.cpp'), *src.glob('*.h')])
    for f in files:
        if 'Tests' in f.name: continue
        for i, line in enumerate(f.read_text(encoding='utf-8-sig').splitlines(), 1):
            got = [m for m in re.findall(r'TEXT\("((?:[^"\\]|\\.)*)"\)', line) if re.search('[\u4e00-\u9fff]', m)]
            if got and (not a.grep or any(re.search(a.grep, g) for g in got)): print(f'{f.name}:{i}: ' + ' | '.join(got))
    return 0


def main():
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    p = argparse.ArgumentParser(prog='tide'); p.add_argument('--root')
    s = p.add_subparsers(dest='cmd', required=True)
    q = s.add_parser('new', help='own checkout and branch'); q.add_argument('name'); q.add_argument('--base', default='origin/dev')
    q = s.add_parser('drop', help='remove such a checkout, the branch stays'); q.add_argument('name')
    q = s.add_parser('build'); q.add_argument('--lines', type=int, default=30)
    q = s.add_parser('shoot'); q.add_argument('spec'); q.add_argument('--words', action='count', default=0); q.add_argument('--out'); q.add_argument('--exe', default=''); q.add_argument('--res', default='1600x900'); q.add_argument('--timeout', type=int, default=420)
    q = s.add_parser('test'); q.add_argument('filter', nargs='?', default='TideIsland.Simulation'); q.add_argument('--timeout', type=int, default=600); q.add_argument('--lines', type=int, default=24)
    q = s.add_parser('verify'); q.add_argument('--newcomer', action='store_true'); q.add_argument('--exe', default=''); q.add_argument('--res', default='1600x900'); q.add_argument('--timeout', type=int, default=420)
    q = s.add_parser('py'); q.add_argument('script', nargs='?', default='MakeMaterials'); q.add_argument('--only', default=''); q.add_argument('--timeout', type=int, default=600); q.add_argument('--lines', type=int, default=30)
    q = s.add_parser('perf'); q.add_argument('--uncapped', action='store_true'); q.add_argument('--quality', type=int, default=-1); q.add_argument('--exe', default=''); q.add_argument('--frames', type=int, default=900); q.add_argument('--res', default='1600x900')
    q = s.add_parser('monkey'); q.add_argument('seeds', nargs='?', default='1,3'); q.add_argument('--minutes', type=int, default=10); q.add_argument('--exe', default=''); q.add_argument('--res', default='1280x720'); q.add_argument('--timeout', type=int, default=280)
    s.add_parser('tryout')
    q = s.add_parser('art'); q.add_argument('mode', nargs='?', default='Art')
    q = s.add_parser('package'); q.add_argument('config', nargs='?', default='Development', choices=['Development', 'Shipping']); q.add_argument('--review', action='store_true', help='a shipping build that still has the checking tools')
    s.add_parser('type')
    q = s.add_parser('sprites'); q.add_argument('module')
    q = s.add_parser('strings'); q.add_argument('files', nargs='*'); q.add_argument('--grep')
    a = p.parse_args()
    root = find_root(a.root)
    sys.exit(globals()['cmd_' + a.cmd](a, root))


if __name__ == '__main__':
    main()
