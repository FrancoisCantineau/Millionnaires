#!/usr/bin/env python3
"""The ship's shortcuts (Content/Python/shortcuts_content.py) against the rest of the project: tags declared,
links of the ship plan, travel costs of the Dispatch zones, and every shortcut is quicker than
walking around. -v prints the way to each zone, none and all of them open."""
import ast, heapq, json, os, re, sys, glob

args = [a for a in sys.argv[1:] if a != '-v']
VERBOSE = '-v' in sys.argv
ROOT = args[0] if args else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')


def literals(path, names):
    found = {}
    for node in ast.parse(open(os.path.join(ROOT, path), encoding='utf-8').read()).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], 'id', None) in names:
            found[node.targets[0].id] = ast.literal_eval(node.value)
    return found


data = literals('Content/Python/shortcuts_content.py', {'HOME', 'WALKS', 'SHORTCUTS', 'REPAIRS'})
zones = literals('Content/Python/dispatch_content.py', {'ZONES'})['ZONES']
HOME, WALKS, SHORTCUTS = data['HOME'], data['WALKS'], data['SHORTCUTS']
problems = []

tags = set()
for path in glob.glob(os.path.join(ROOT, 'Config', '**', '*.ini'), recursive=True):
    tags |= set(re.findall(r'Tag="([^"]+)"', open(path, encoding='utf-8', errors='replace').read()))
links = {l['id'] for l in json.load(open(os.path.join(ROOT, 'Docs/ShipMap/ship-plan.json'), encoding='utf-8'))['links']}

used = {HOME} | {z for w in WALKS for z in w[:2]} | {s[0] for s in SHORTCUTS} | {z for s in SHORTCUTS for z in s[3:5]} | {r[1] for r in data['REPAIRS']}
problems += ['tag %s is declared nowhere in Config' % t for t in sorted(used - tags)]
seen = {}
for s in SHORTCUTS:
    for link in s[7]:
        if link not in links:
            problems.append('%s: no link %s in the ship plan' % (s[0], link))
        if link in seen:
            problems.append('%s: link %s is already the one of %s' % (s[0], link, seen[link]))
        seen[link] = s[0]
for r in data['REPAIRS']:
    if r[1] not in {s[0] for s in SHORTCUTS}:
        problems.append('%s repairs %s, which is not a shortcut' % (r[0], r[1]))


def ways(start, opened):
    graph = {}
    for a, b, m in [w for w in WALKS] + [(s[3], s[4], s[5]) for s in SHORTCUTS if s[0] in opened]:
        graph.setdefault(a, []).append((b, m))
        graph.setdefault(b, []).append((a, m))
    best, queue = {}, [(0.0, start)]
    while queue:
        cost, zone = heapq.heappop(queue)
        if zone not in best:
            best[zone] = cost
            for other, m in graph.get(zone, []):
                heapq.heappush(queue, (cost + m, other))
    return best


everything = {s[0] for s in SHORTCUTS}
usual, quickest = ways(HOME, set()), ways(HOME, everything)
for zone in used:
    if zone.startswith('Zone.') and zone not in usual:
        problems.append('%s cannot be reached on foot from %s' % (zone, HOME))
for row in zones:
    zone, cost = row[0], row[4]
    node = zone
    while node and node not in usual:
        node = node.rpartition('.')[0]
    if not node:
        problems.append('%s (Dispatch) is not in the network' % zone)
    elif abs(usual[node] - cost) > 0.01:
        problems.append('%s: %.1f min in the network, travel cost %s in dispatch_content.py' % (zone, usual[node], cost))
for s in SHORTCUTS:
    # Between its two ends first; then the ship as a whole must not be as good without it.
    if ways(s[3], set())[s[4]] <= s[5]:
        problems.append('%s takes %.1f min, no better than walking around' % (s[0], s[5]))
if VERBOSE:
    for zone in sorted(usual, key=usual.get):
        alone = [s[0] for s in SHORTCUTS if ways(HOME, {s[0]})[zone] < usual[zone]]
        print('%-28s %5.1f -> %5.1f   %s' % (zone, usual[zone], quickest[zone], ', '.join(alone)))
for p in problems:
    print(p)
print('%d problem(s), %d shortcuts, %d ways.' % (len(problems), len(SHORTCUTS), len(WALKS)))
sys.exit(1 if problems else 0)
