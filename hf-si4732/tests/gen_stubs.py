# Usage: gen_stubs.py PREPROCESSED_C OUT_C SIZES_FILE SYMBOL...
# Stubs for symbols the tested files use but nothing in the harness defines. SIZES_FILE: "name size" lines
# from the firmware ELF; data stubs get that size (default 64) plus 256 bytes of slack.
import re, sys
pp = open(sys.argv[1]).read()
out = open(sys.argv[2], 'w')
sizes = {}
for line in open(sys.argv[3]):
    p = line.split()
    if len(p) == 2: sizes[p[0]] = max(sizes.get(p[0], 0), int(p[1], 16))
syms = sorted(set(sys.argv[4:]))
out.write('#include <stddef.h>\nextern void stub_log(const char *name);\nextern long stub_ret(const char *name);\n')
data = []
for s in syms:
    if re.search(r'\b' + re.escape(s) + r'\s*\(', pp):
        out.write('long %s() { stub_log("%s"); return stub_ret("%s"); }\n' % (s, s, s))
    else:
        n = sizes.get(s, 64)
        out.write('unsigned char %s[%d + 256] __attribute__((aligned(16)));\n' % (s, n))
        data.append((s, n))
out.write('struct stub_data { unsigned char *p; size_t size; const char *name; } g_stub_data[] = {\n')
for s, n in data:
    out.write('\t{ %s, %d, "%s" },\n' % (s, n, s))
out.write('};\nconst size_t g_stub_data_count = %d;\n' % len(data))
