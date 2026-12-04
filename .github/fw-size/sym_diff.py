"""Functions / objects whose size changed between two `objdump -t` listings (base, branch)."""
import sys, re

def syms(p):
    out = {}
    for ln in open(p):
        m = re.match(r'^[0-9a-f]+ .{7} (\S+)\s+([0-9a-f]+) (\S+)$', ln.rstrip())
        if m and m.group(1).startswith('.') and m.group(1) not in ('*ABS*', '*UND*'):
            out[m.group(3)] = out.get(m.group(3), 0) + int(m.group(2), 16)
    return out

a, b = syms(sys.argv[1]), syms(sys.argv[2])
rows = []
for k in sorted(set(a) | set(b)):
    x, y = a.get(k), b.get(k)
    if x != y:
        rows.append((k, x, y, (y or 0) - (x or 0)))
print('| symbol | base | branch | delta |')
print('| --- | --- | --- | --- |')
for k, x, y, d in sorted(rows, key=lambda r: -abs(r[3])):
    print(f'| `{k}` | {x if x is not None else "-"} | {y if y is not None else "-"} | {d:+d} |')
print(f'\n{len(rows)} symbols changed size or appeared/disappeared; sum of deltas {sum(r[3] for r in rows):+d} B')
