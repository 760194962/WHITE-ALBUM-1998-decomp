"""Builds check.c with a 32-bit Visual C++ and runs it on the user's own game.

  py decomp/check.py --vc <Visual C++ folder> --game <game directory>

Every function of this folder runs side by side with the machine code of WhiteAlb.exe
(see check.c), on random input and on every entry of every .pak. The game directory is
only read; files the test writes go to a temporary folder."""
import argparse, concurrent.futures as cf, glob, os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def vc_env(vc):
    return dict(os.environ, INCLUDE=os.path.join(vc, 'include'), LIB=os.path.join(vc, 'lib'),
                PATH=os.path.join(vc, 'bin') + os.pathsep + os.environ['PATH'])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--vc', default=os.environ.get('WA_VC'), required='WA_VC' not in os.environ)
    ap.add_argument('--only', help='text, sys, files, draw, pict, effect, frame, light, font, message, day, or part of a .pak name')
    ap.add_argument('--game', default=os.environ.get('WA_GAME'), required='WA_GAME' not in os.environ)
    ap.add_argument('--exe', help='WhiteAlb.exe Ver.2.01 as Leaf made it, when the one in the game folder is changed (_inmm and the like)')
    ap.add_argument('--c', action='store_true', help='the C beside the assembly (WA_C), which the port uses')
    a = ap.parse_args()
    exe = a.exe or os.path.join(a.game, 'WhiteAlb.exe')
    # files that are the same byte for byte in every function: match.py says all there is to say
    same = ('answer.c', 'chara.c', 'choice.c', 'command.c', 'data.c', 'ending.c', 'gallery.c', 'kana.c', 'logo.c', 'main.c', 'music.c', 'opening.c', 'player.c', 'save.c', 'scene.c',
            'script.c', 'stage.c', 'status.c', 'sysmenu.c', 'talk.c', 'topic.c', 'view.c', 'week.c', 'weekplan.c', 'wipe.c')
    src = [s for s in sorted(glob.glob(os.path.join(HERE, '*.c'))) if os.path.basename(s) not in same]
    with tempfile.TemporaryDirectory() as td:
        cl = [os.path.join(a.vc, 'bin', 'CL.EXE'), '/nologo', '/W3', '/O2', '/DWA_CHECK'] + ['/DWA_C'] * a.c
        env = vc_env(a.vc)
        kinds = {'frame.c': ['/DWA_REAL'], 'check.c': ['/DWA_REAL'], 'tag.c': ['/DWA_TAGS'], 'day.c': ['/DWA_DAYS']}      # see wa.h
        rest = [s for s in src if os.path.basename(s) not in kinds]

        def compile(args):
            return subprocess.run(cl + ['/c', *args], cwd=td, env=env, capture_output=True, text=True, errors='replace')

        with cf.ThreadPoolExecutor(4) as ex:
            for r in ex.map(compile, [rest] + [k + [os.path.join(HERE, n)] for n, k in kinds.items()]):
                if r.returncode or 'warning' in r.stdout:
                    print(r.stdout + r.stderr)
                if r.returncode:
                    return 1
        r = subprocess.run([cl[0], '/nologo', '/Fecheck.exe', *sorted(os.path.basename(s)[:-2] + '.obj' for s in src),
                            '/link', '/SUBSYSTEM:CONSOLE', '/BASE:0x10000000', '/FIXED', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'advapi32.lib', 'winmm.lib'],
                           cwd=td, env=env, capture_output=True, text=True, errors='replace')
        if r.returncode or 'warning' in r.stdout:
            print(r.stdout + r.stderr)
        if r.returncode:
            print('no check.exe (a silent stop at the link: LINK.EXE of 5.0 needs msvcp50.dll beside it)')
            return 1

        def run(args):
            wd = tempfile.mkdtemp(dir=td)
            return args, subprocess.run([os.path.join(td, 'check.exe'), exe, *args], cwd=wd, capture_output=True,
                                        text=True, errors='replace', timeout=600)

        jobs = [['text'], ['sys'], ['files'], ['draw'], ['pict'], ['effect'], ['frame'], ['light'], ['font'], ['message'], ['day']] + [['pak', p] for p in sorted(glob.glob(os.path.join(a.game, '*.pak')))]
        if a.only:
            jobs = [j for j in jobs if a.only.lower() in os.path.basename(j[-1]).lower()]
        bad = 0
        with cf.ThreadPoolExecutor(6) as ex:
            for args, p in ex.map(run, jobs):
                print('%-12s %s' % (os.path.basename(args[-1]), p.stdout.strip() or 'exit code %#x' % (p.returncode & 0xffffffff)))
                bad += p.returncode != 0
    print('all the same' if not bad else '%d of %d parts differ' % (bad, len(jobs)))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
