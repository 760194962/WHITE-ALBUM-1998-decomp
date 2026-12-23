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
    ap.add_argument('--only', help='text, sys, files, draw, pict, effect, light, font, message, or part of a .pak name')
    ap.add_argument('--game', default=os.environ.get('WA_GAME'), required='WA_GAME' not in os.environ)
    a = ap.parse_args()
    exe = next(p for p in (os.path.join(a.game, n) for n in ('WhiteAlb.org', 'WhiteAlb.exe')) if os.path.exists(p))
    src = sorted(glob.glob(os.path.join(HERE, '*.c')))
    with tempfile.TemporaryDirectory() as td:
        r = subprocess.run([os.path.join(a.vc, 'bin', 'CL.EXE'), '/nologo', '/W3', '/O2', '/DWA_CHECK', '/Fecheck.exe', *src,
                            '/link', '/SUBSYSTEM:CONSOLE', '/BASE:0x10000000', '/FIXED', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'advapi32.lib', 'winmm.lib'],
                           cwd=td, env=vc_env(a.vc), capture_output=True, text=True, errors='replace')
        if r.returncode or 'warning' in r.stdout:
            print(r.stdout + r.stderr)
        if r.returncode:
            print('no check.exe (a silent stop at the link: LINK.EXE of 5.0 needs msvcp50.dll beside it)')
            return 1

        def run(args):
            wd = tempfile.mkdtemp(dir=td)
            return args, subprocess.run([os.path.join(td, 'check.exe'), exe, *args], cwd=wd, capture_output=True,
                                        text=True, errors='replace', timeout=600)

        jobs = [['text'], ['sys'], ['files'], ['draw'], ['pict'], ['effect'], ['light'], ['font'], ['message']] + [['pak', p] for p in sorted(glob.glob(os.path.join(a.game, '*.pak')))]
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
