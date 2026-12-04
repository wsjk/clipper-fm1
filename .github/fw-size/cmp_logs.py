import sys, re
BAD = re.compile(r'FAIL|error:|Assertion|Abort trap|Segmentation|[1-9][0-9]* failed|ERROR')
def steps(p):
    out, cur, pre = {}, '(pre)', []
    for line in open(p, errors='replace'):
        if line.startswith('== '):
            cur = line[3:].strip(); out.setdefault(cur, [])
        elif BAD.search(line) and not re.search(r'\b0 failed', line):
            out.setdefault(cur, []).append(line.strip()[:160])
    return out
a, b = steps(sys.argv[1]), steps(sys.argv[2])
print('steps: base', len(a), 'branch', len(b))
for k in list(dict.fromkeys(list(a) + list(b))):
    ea, eb = a.get(k), b.get(k)
    if ea or eb or ea is None or eb is None:
        print('---', k[:110])
        print('   base  :', 'missing' if ea is None else (ea[:3] or 'ok'))
        print('   branch:', 'missing' if eb is None else (eb[:3] or 'ok'))
