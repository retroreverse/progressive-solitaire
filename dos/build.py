"""Build SFASOL.DLL (Progressive Klondike Solitaire 1.03, DOS) from ../src, headless under dosbox-staging.

    python3 build.py [wg3] [wg12] [mbbs]  clean rebuild, link, cmp with the released DLL (default: all three)
    python3 build.py compile wg3 [NAME]   only compile

    wg3    Worldgroup 3 DOS     Borland C++ 5.0, TLINK 7.1, Phar Lap 286 SDK 3.1; start-up object: see STARTUP
    wg12   Worldgroup 1/2 DOS   Borland C++ 4.52, TLINK 7.00, Phar Lap 286 SDK 3.1
    mbbs   The Major BBS 6.25   Borland C++ 3.1, TLINK 5.1, Phar Lap 286 SDK 3.1

Everything is made in build/<target>/work, which is deleted first; the DLL is exactly what TLINK wrote.
Exit 0 only if every requested DLL is byte-identical to the released one.
"""
import io, os, re, shutil, subprocess, sys, time, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE / '../src'                                    # shared with ../nt
RESEARCH = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research'
SDK3 = Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC')    # WG 3.00 DOS source CD
WG = RESEARCH / 'wg200-patches'
GAMES = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Progressive Klondike Solitaire')
KIT = RESEARCH / 'point-patches-fromtag/work/td/build/drive'

MODULE = ['SFASOL', 'SOLGAME', 'SOLAGENT']                 # SOLAGENT and AGENTLIB: not for The Major BBS
LIBRARY = ['ROTATE', 'SHA', 'ISONLINE', 'PRODUCT', 'RANDOM', 'REGCHECK', 'SETOTHER', 'SPR2', 'FINDUSER', 'UPTEXT',
           'REGLABEL', 'VSPR2', 'AGENTLIB']                                       # as in the DLL
CLIENT = ['SOLAGENT', 'AGENTLIB']                                                 # The Major BBS has no client programs
# GCRULES.MAK of the WG 3.00 SDK, OS=DOS MODEL=P; -g0 lifts its limit on warnings
OPTIONS3 = ('-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -d -DTSC_C -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op '
            '-weas -wpin -wamb -wamp -wdef -wnod -w-pro -wstv -wuse -wcln -wsig -wucp -g0').split()

TARGETS = {
    'wg3': dict(
        zip='Progressive Klondike Solitaire - SFASOL 1.03 DOS [5081a2].zip',
        sha='d97886599e7b518b140c8126394d1eb098ec22c04f1b7b42ca76f6cb0275ff42',
        mounts={'b': RESEARCH / 'dos-ico/toolchain/BC50',          # Borland C++ 5.0: BCC, headers; TASM 4.0
                'i': RESEARCH / 'elwynor-rebuilds/toolchains/borland-5.0-jan96-dod/BC5',   # IMPLIB, TLINK 7.1
                'm': RESEARCH / 'wg313-dos/toolchain/BC5',         # Borland C++ 5.0x: MATHH.LIB
                'p': RESEARCH / 'dos-ico/toolchain/PHAR312',       # Phar Lap 286|DOS-Extender SDK 3.1
                's': SDK3 / 'SRC__INCDOS.ZIP/INC'}),               # Worldgroup 3.00 SDK headers
    'wg12': dict(
        zip='Progressive Klondike Solitaire - SFASOL 1.03 DOS [d54b3b].zip',
        sha='4a8bf37d4d892e19460549046affa6c7686a92b12355ae56681bfc27dcca4daf',
        mounts={'b': WG / 'toolchain/BC45',                        # Borland C++ 4.52: BCC, TLINK 7.00, MATHH.LIB
                'p': WG / 'toolchain/PHAR312',                     # Phar Lap 286|DOS-Extender SDK 3.1
                's': WG / 'work/base200/src',                      # Worldgroup SDK headers, MAKDLL.CFG
                'l': WG / 'toolchain/WG20DLIB'}),                  # Worldgroup SDK import libraries
    'mbbs': dict(
        zip='Progressive Klondike Solitaire - SFASOL 1.03 DOS [49d76d].zip',
        sha='cf38be2438746447b67bd95adfc9995f69fd7d88461c246f9e020d3e3b2ed674',
        mounts={'b': KIT / 'BC31',                                 # Borland C++ 3.1: BCC, TLINK 5.1, MATHH.LIB
                'p': KIT / 'RUN286',                               # Phar Lap 286|DOS-Extender SDK 3.1
                's': KIT / 'BBSV6/SRC',                            # Major BBS 6.2 SDK headers, MAKDLL.CFG
                'l': KIT / 'BBSV6/DLIB'}),                         # Major BBS 6.2 SDK import libraries
}

# STARTUP: TLINK 7.1 needs a start-up object with an entry point, and Galacticomm's bc5\lib\c0phdll.obj is
# lost.  This is the reconstruction that the other WG 3.00 DOS builds of this workspace use (see HANDOFF.md).
C0ASM = RESEARCH / 'dos-gsbl-wg3/src96/c0wgdll.asm'
C0ASM_SHA = 'c587051caa0e38f11fb90a87581c01d3baf27420454e570415761a2f93fed540'
C0OBJ_SHA = '3c836cff99db1fd23afefc594c88eae9de8d76b9bb9a150fbab7d2d541deecb9'
FARORDER = ("FARORDER segment word public 'FAR_DATA' ; LLM-RESTORED\n"
            'FARORDER ends                   ; LLM-RESTORED\n')
# Phar Lap's C0PHDLL.OBJ has a public BCC286_EXE in its data; the released DLL exports it at DGROUP:002C.
C0DATA = "                dw      0,0,0,0,0,0     ; 2Ch\n"
C0NAMED = "        public  BCC286_EXE              ; LLM-RESTORED\nBCC286_EXE      dw      0,0,0,0,0,0     ; 2Ch\n"
C0ASM_TIME = (2026, 12, 11, 8, 38, 56, 0, 0, -1)         # TASM stores it in the object


def put(path, lines, code='ascii'):
    path.write_bytes(('\r\n'.join(lines) + '\r\n').encode(code))


def reference(name):
    """The released DLL, taken out of the vendor's archive again for every build."""
    t = TARGETS[name]
    with zipfile.ZipFile(GAMES / t['zip']) as outer, \
            zipfile.ZipFile(io.BytesIO(outer.read('SFASOLS.ZIP'))) as inner:
        data, msg = inner.read('SFASOL.DLL'), inner.read('SFASOL.MSG')
    assert sha256(data).hexdigest() == t['sha'], 'reference DLL changed'
    ref = HERE / 'ref' / name
    ref.mkdir(parents=True, exist_ok=True)
    (ref / 'SFASOL.DLL').write_bytes(data); (ref / 'SFASOL.MSG').write_bytes(msg)
    return data, msg


def message_header(msg):
    """The option and message numbers: the position in the .MSG file, not counting LANGUAGE."""
    text, names, pos = msg.decode('latin1'), [], 0
    while (start := text.find('{', pos)) >= 0:
        end = text.index('}', start)
        while text[end - 1] == '~': end = text.index('}', end + 1)          # ~} is a brace in the text
        name = text[pos:start].split()[-1]              # the word before the brace, on its line or on one before
        if name != 'LANGUAGE': names.append(name)
        pos = end + 1
    return [f'#define {n:<8} {i}' for i, n in enumerate(names)]


def put_startup(work):
    raw = C0ASM.read_bytes()
    assert sha256(raw).hexdigest() == C0ASM_SHA, f'{C0ASM} changed'
    text = raw.decode('ascii').replace('\r\n', '\n')
    assert text.count('_TEXT   ends\n') == 2 and text.count(C0DATA) == 1
    text = text.replace(C0DATA, C0NAMED).replace('_TEXT   ends\n', '_TEXT   ends\n' + FARORDER, 1)
    put(work / 'C0WGDLL.ASM', text.removesuffix('\n').split('\n'))
    os.utime(work / 'C0WGDLL.ASM', (time.mktime(C0ASM_TIME),) * 2)


def put_def(work, name):
    """An SDK .DEF with its #ifdef blocks resolved for GCDOS; IMPLIB does not know them."""
    live = [True]; out = []
    for line in (SDK3 / 'SRC__DLIBDOS.ZIP/DLIB' / name).read_text('cp437').splitlines():
        w = line.split()
        if w[:1] == ['#ifdef']: live.append(live[-1] and w[1] == 'GCDOS')
        elif w[:1] == ['#ifndef']: live.append(live[-1] and w[1] != 'GCDOS')
        elif w[:1] == ['#else']: live[-1] = live[-2] and not live[-1]
        elif w[:1] == ['#endif']: live.pop()
        elif live[-1]: out.append(line.rstrip())
    put(work / name, out)


def dosbox(work, mounts, lines):
    path = r'path b:\bin;i:\bin' if 'i' in mounts else r'path b:\bin'
    put(work / 'RUN.BAT', ['@echo off', path] + lines)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    args = ['timeout', '900', 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in mounts.items(): args += ['-c', f'mount {d} {p} -ro']
    args += ['-c', f'mount w {work}', '-c', 'w:', '-c', 'call RUN.BAT', '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode


def report(work, names):
    ok = True
    for n in names:
        p = work / (n + '.LOG')
        text = p.read_text('cp437').splitlines() if p.exists() else ['Error: not run']
        bad = [l for l in text if l.lstrip('* ').startswith(('Error', 'Fatal', 'Undefined')) and 'None' not in l]
        warn = [l for l in text if l.startswith('Warning') and 'None' not in l]
        if bad or warn: print(f'  {n}: {len(bad)} errors, {len(warn)} warnings')
        for l in (bad + warn)[:25]: print('    ' + l)
        ok = ok and not bad
    return ok


def build(name, only=None):
    t = TARGETS[name]; base = HERE / 'build' / name; work = base / 'work'
    module, library = ([u for u in units if name != 'mbbs' or u not in CLIENT] for units in (MODULE, LIBRARY))
    units = module + library
    names = only or units
    if only is None:
        if work.exists(): shutil.rmtree(work)
        for n in ('SFASOL.DLL', 'SFASOL.MAP'): (base / n).unlink(missing_ok=True)
    work.mkdir(parents=True, exist_ok=True)
    ref, msg = reference(name)
    put(work / 'SFASOLM.H', message_header(msg)); shutil.copyfile(HERE / 'SFASOL.DEF', work / 'SFASOL.DEF')
    for p in sorted(SRC.glob('*.[CH]')): put(work / p.name, p.read_text('utf-8').splitlines(), 'cp437')   # as DOS has it
    if name == 'wg3': options = OPTIONS3
    else:       # the SDK's own options; its -n and -I directories and its -g limit on warnings are replaced
        cfg = next(p for p in t['mounts']['s'].iterdir() if p.name.lower() == 'makdll.cfg').read_text('latin1')
        cfg = cfg.replace('\x1a', ' ').split()
        options = [o for o in cfg if not o.startswith(('-n', '-I', '-g'))] + ['-g0'] + (['-DMBBS6'] if name == 'mbbs' else [])
    put(work / 'COMPILE.CFG', options + [r'-IW:\;S:\;B:\INCLUDE;P:\INC'])
    put(work / 'TURBOC.CFG', []); put(work / 'TLINK.CFG', [])
    # -d merges equal strings.  The released Worldgroup 3 module has them unmerged in its own three units.
    bat = [f'bcc @COMPILE.CFG {"-d-" if name == "wg3" and u in MODULE else "-d"} {u}.C > {u}.LOG' for u in names]
    if only is not None:
        dosbox(work, t['mounts'], bat)
        return 0 if report(work, names) else 1
    tools = []
    objects = [u + ' +' for u in module[:-1]] + [module[-1], 'SFASOL.DLL', 'SFASOL.MAP']
    # The vendor's own units came from a library: see HANDOFF.md.
    put(work / 'SFALIB.RSP', [f'+{u} &' for u in library[:-1]] + [f'+{library[-1]}'])
    bat += ['tlib SFALIB /C @SFALIB.RSP > TLIB.LOG']
    if name == 'wg3':
        put_startup(work); put_def(work, 'WGSERVER.DEF'); put_def(work, 'GALGSBL.DEF')
        tools = ['WGSERVER', 'GALGSBL', 'TASM']
        bat += [f'implib {n}.LIB {n}.DEF > {n}.LOG' for n in tools[:2]] + ['tasm /m2 C0WGDLL.ASM > TASM.LOG']
        put(work / 'BUILD.LNK', [r'C0WGDLL P:\BC4\LIB\FPDMY +'] + objects
            + [r'P:\BC4\LIB\PHAPI M:\LIB\MATHH SFALIB WGSERVER GALGSBL /m /n /s /Twd', 'SFASOL.DEF'])
        tlink = r'i:\bin\tlink'
    else:
        lib = r'P:\BC3\LIB' if name == 'mbbs' else r'P:\BC4\LIB'
        start = rf'{lib}\C0PHDLL {lib}\FPDMY +'
        put(work / 'BUILD.LNK', [start] + objects
            + [rf'{lib}\PHAPI B:\LIB\MATHH SFALIB L:\GALIMP L:\GSBLIMP /m /n /s /Twd', 'SFASOL.DEF'])
        tlink = 'tlink'
    bat += [f'{tlink} @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto end', 'echo ok > LINK.OK', ':end']
    print(f'{name}:')
    rc = dosbox(work, t['mounts'], bat)
    ok = report(work, units + tools + ['TLIB', 'LINK'])
    if name == 'wg3':
        c0 = work / 'C0WGDLL.OBJ'
        if not c0.exists() or sha256(c0.read_bytes()).hexdigest() != C0OBJ_SHA:
            print('  C0WGDLL.OBJ NOT as expected'); ok = False
    done = (work / 'LINK.OK').exists()
    print(f'  {len(units)} units; dosbox exit {rc}; TLINK {"ok" if done else "FAILED"}')
    if not (ok and rc == 0 and done): return 1
    for n in ('SFASOL.DLL', 'SFASOL.MAP'): shutil.copyfile(work / n, base / n)
    built = (base / 'SFASOL.DLL').read_bytes()
    print(f'  reference {len(ref)} bytes  sha256 {sha256(ref).hexdigest()}')
    print(f'  built     {len(built)} bytes  sha256 {sha256(built).hexdigest()}')
    status = subprocess.run(['cmp', '-s', base / 'SFASOL.DLL', HERE / 'ref' / name / 'SFASOL.DLL']).returncode
    print(f'  cmp -s exit {status}')
    return status


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['compile']: sys.exit(build(a[1], a[2:]))
    sys.exit(max([build(n) for n in (a or TARGETS)]))
