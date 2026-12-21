"""Generate a C differential test: external/printf sprintf_ vs helper/tiny_printf.c.

usage: python gen_printf_test.py <hf-si4732 dir> <out.c>
"""
import os, random, re, sys

root, out = sys.argv[1], sys.argv[2]
random.seed(12345)

# --- format strings actually used by the built sources -------------------------
mk = open(os.path.join(root, 'Makefile'), encoding='latin-1').read()
srcs = sorted(set(m.replace('.o', '.c') for m in re.findall(r'OBJS \+= ([\w/]+\.o)', mk)))
real = set()
for f in srcs:
    p = os.path.join(root, f)
    if not os.path.exists(p):
        continue
    s = open(p, encoding='latin-1').read()
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    for m in re.finditer(r'\bsprintf\s*\(', s):
        stmt = s[m.end():m.end() + 400].split(';')[0]
        for lit in re.findall(r'"((?:[^"\\]|\\.)*)"', stmt):
            if '%' in lit:
                real.add(lit)

SPEC = re.compile(r'%([-+ #0]*)(\*|\d+)?(?:\.(\*|\d*))?([hlzjt]*)([a-zA-Z%])')

def c_str(s):
    return '"' + ''.join(c if c not in '"\\' and 32 <= ord(c) < 127 else '\\%03o' % ord(c) for c in s) + '"'

def rnd_int(signed):
    k = random.random()
    if k < 0.15: v = 0
    elif k < 0.45: v = random.randint(0, 99)
    elif k < 0.7: v = random.randint(0, 99999)
    else: v = random.getrandbits(32)
    if signed:
        v = v & 0x7FFFFFFF
        if random.random() < 0.4: v = -v
        return f'(int){v}'
    return f'{v}u'

def rnd_s():
    n = random.choice([0, 1, 2, 3, 4, 5, 8, 12, 20])
    return c_str(''.join(random.choice('ABCxyz019 .-/') for _ in range(n)))

def args_for(fmt):
    a = []
    for flags, width, prec, length, conv in SPEC.findall(fmt):
        if width == '*': a.append(f'(int){random.randint(-12, 12)}')
        if prec == '*': a.append(f'(int){random.randint(-3, 12)}')
        if conv in 'di': a.append(rnd_int(True))
        elif conv in 'uoxX': a.append(rnd_int(False))
        elif conv == 'c': a.append(str(random.randint(32, 126)))
        elif conv == 's': a.append(rnd_s())
    return a

def rnd_fmt():
    parts = []
    for _ in range(random.randint(1, 4)):
        if random.random() < 0.5:
            parts.append(random.choice(['', 'A', ':', ' x ', '.', 'Hz', '-']))
        conv = random.choice('diuoxXcs%')
        if conv == '%':
            parts.append('%%'); continue
        flags = ''.join(random.sample('-0+ ', random.randint(0, 2)))
        width = random.choice(['', '', '1', '2', '3', '5', '8', '12', '*'])
        prec = random.choice(['', '', '', '.', '.0', '.1', '.3', '.6', '.*'])
        length = random.choice(['', '', '', 'h', 'hh'])  # no 'l': long is 64-bit on the PC, 32-bit on the radio
        parts.append('%' + flags + width + prec + length + conv)
    return ''.join(parts)

cases = []
for fmt in sorted(real):
    for _ in range(60):
        cases.append((fmt, args_for(fmt)))
for _ in range(6000):
    fmt = rnd_fmt()
    for _ in range(4):
        cases.append((fmt, args_for(fmt)))

with open(out, 'w') as o:
    o.write('#include <stdio.h>\n#include <string.h>\n')
    o.write('int sprintf_(char*, const char*, ...);\nint tiny_sprintf_(char*, const char*, ...);\n')
    o.write('void _putchar(char c) { (void)c; }\nstatic long fails, n;\n')
    o.write('#define T(f, ...) do { char a[256], b[256]; memset(a, 0x55, sizeof a); memset(b, 0x55, sizeof b);'
            ' int ra = sprintf_(a, f, ##__VA_ARGS__); int rb = tiny_sprintf_(b, f, ##__VA_ARGS__); n++;'
            ' if (ra != rb || memcmp(a, b, ra + 1)) { if (fails++ < 15) printf("FAIL fmt=[%s] ref=[%s](%d) tiny=[%s](%d)\\n", f, a, ra, b, rb); } } while (0)\n')
    # small functions: gcc is very slow on one huge main()
    chunks = [cases[i:i + 200] for i in range(0, len(cases), 200)]
    for i, chunk in enumerate(chunks):
        o.write('static void t%d(void) {\n' % i)
        for fmt, a in chunk:
            o.write('T(' + ', '.join([c_str(fmt)] + a) + ');\n')
        o.write('}\n')
    o.write('int main(void) {\n' + ''.join('t%d();\n' % i for i in range(len(chunks))))
    o.write('printf("%ld cases (%d real formats), %ld failures\\n", n, ' + str(len(real)) + ', fails);\nreturn fails != 0;\n}\n')
print(len(real), 'real formats;', len(cases), 'cases')
