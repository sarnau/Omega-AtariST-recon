import json, sys, collections
TANKS = ['OGRE', 'EIDOLON', 'PANDA', 'MIRAGE', 'BUSTER', 'DINKY', 'DUCKY',
         'INTREPID', 'HUNTER', 'SCOUT', 'STRIKER', 'WANDER', 'VIPER']
files = {'AUSTIN': 'austin.jsonl', 'HOUSTON': 'houston.jsonl', 'SMALL': 'small.jsonl'}
if len(sys.argv) > 1:
    TANKS = sys.argv[1].split(',')
    files = dict(a.split('=') for a in sys.argv[2:])
def blank(): return dict(W=0, L=0, D=0, S=0, T=0, ticks=0, n=0, kill=0, dry=0, lost_kill=0, lost_dry=0)
per = {m: {t: blank() for t in TANKS} for m in files}
allr = {t: blank() for t in TANKS}
mat = collections.Counter(); matm = {m: collections.Counter() for m in files}
res_count = {m: collections.Counter() for m in files}
slot = {m: collections.Counter() for m in files}
pairout = collections.defaultdict(collections.Counter)
tk = {m: [] for m in files}
for m, fn in files.items():
    for line in open(fn):
        r = json.loads(line)
        a, b, res = r['a'], r['b'], r['res']
        res_count[m][res] += 1
        tk[m].append(r['ticks'])
        for t in (a, b):
            for d in (per[m][t], allr[t]):
                d['ticks'] += r['ticks']; d['n'] += 1
        key = tuple(sorted((a, b)))
        if res in ('a', 'b'):
            w, l = (a, b) if res == 'a' else (b, a)
            li = 1 if res == 'a' else 0
            how = 'kill' if r['out'][li]['destroyed'] else 'dry'
            for d in (per[m][w], allr[w]):
                d['W'] += 1; d[how] += 1
            for d in (per[m][l], allr[l]):
                d['L'] += 1; d['lost_' + how] += 1
            mat[(w, l)] += 1; matm[m][(w, l)] += 1
            slot[m][res] += 1
            pairout[(m,) + key][w] += 1
        else:
            k = {'draw': 'D', 'stalemate': 'S', 'timeout': 'T'}[res]
            for t in (a, b):
                per[m][t][k] += 1; allr[t][k] += 1
            pairout[(m,) + key][k] += 1
def score(d): return d['W'] + 0.5 * d['D'] + 0.25 * (d['S'] + d['T'])
def table(recs):
    rows = sorted(recs.items(), key=lambda kv: (-score(kv[1]), -kv[1]['W'], kv[0]))
    out = []
    for i, (t, d) in enumerate(rows, 1):
        g = d['n']
        out.append((i, t, d['W'], d['L'], d['D'], d['S'], d['T'], score(d), 100 * d['W'] / g, d['ticks'] / g, d['kill'], d['dry'], d['lost_kill'], d['lost_dry']))
    return out
hdr = '| Rank | Tank | W | L | D | Stalemate | Timeout | Score | Win % | Avg ticks | wins by kill | wins by fuel-out | lost: destroyed | lost: ran dry |'
print('## overall'); print(hdr)
for r in table(allr):
    print('| %d | %s | %d | %d | %d | %d | %d | %.2f | %.1f %% | %.0f | %d | %d | %d | %d |' % r)
ranks = {}
for m in files:
    print('## ' + m, dict(res_count[m]), 'slot0 wins', slot[m]['a'], 'slot1 wins', slot[m]['b'],
          'ticks mean %.0f max %d' % (sum(tk[m]) / len(tk[m]), max(tk[m])))
    print(hdr)
    for r in table(per[m]):
        ranks[(m, r[1])] = (r[0], r[8])
        print('| %d | %s | %d | %d | %d | %d | %d | %.2f | %.1f %% | %.0f | %d | %d | %d | %d |' % r)
print('## map-by-map')
for t, _ in sorted(allr.items(), key=lambda kv: (-score(kv[1]), -kv[1]['W'], kv[0])):
    rs = [ranks[(m, t)] for m in files]
    print('| %s | ' % t + ' | '.join('%d (%.1f %%)' % x for x in rs) + ' | %d-%d |' % (min(x[0] for x in rs), max(x[0] for x in rs)))
print('## matrix row beat column (all maps)')
w = 9
print(' ' * 10 + ''.join(f'{t[:8]:>{w}}' for t in TANKS))
for r in TANKS:
    print(f'{r:<10}' + ''.join(f'{"-" if r == c else mat[(r, c)]:>{w}}' for c in TANKS))
print('## pair outcomes (map, pair): counts')
for k in sorted(pairout):
    print(k, dict(pairout[k]))
