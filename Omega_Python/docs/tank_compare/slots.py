import json, collections, sys
files = sys.argv[1:] or ['austin.jsonl', 'houston.jsonl', 'small.jsonl']
w = collections.Counter(); n = collections.Counter()
for fn in files:
    for l in open(fn):
        r = json.loads(l)
        for s, t in ((0, r['a']), (1, r['b'])):
            n[(t, s)] += 1
            if r['res'] == 'ab'[s]:
                w[(t, s)] += 1
for t in sorted({k[0] for k in n}):
    print('%-9s slot0 %.1f%%  slot1 %.1f%%' % (t, 100*w[(t,0)]/n[(t,0)], 100*w[(t,1)]/n[(t,1)]))
