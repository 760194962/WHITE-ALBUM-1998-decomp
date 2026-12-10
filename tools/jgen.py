"""Convert J("日本語") literals in a UTF-8 C template into Shift-JIS escaped C strings.
usage: py -3 jgen.py in.c.in out.c"""
import re, sys
src = open(sys.argv[1], encoding='utf-8').read()

def esc(m):
    s = m.group(1)
    b = s.encode('cp932')
    out = ''.join('\\x%02x' % c if c >= 0x80 or c < 0x20 or c in (0x22, 0x5c) else chr(c) for c in b)
    # split after hex escapes followed by hex-looking chars
    out = re.sub(r'(\\x[0-9a-f]{2})(?=[0-9a-fA-F])', r'\1""', out)
    return '"%s" /* %s */' % (out, s.replace('*/', '* /'))

dst = re.sub(r'J\("((?:[^"\\]|\\.)*)"\)', esc, src)
open(sys.argv[2], 'w', encoding='utf-8', newline='\n').write(dst)
