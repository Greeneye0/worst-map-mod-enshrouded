# The Beehive row (asked by Offshade, 2026-12-28): the wild hives that hang in trees and drop honey and wax
# (LootPickup_Food_Sweets_BeeHive_Wasp). One spot per tree (hives within 5 m of each other, the amount is how many),
# under Materials, with the game's own name and icon. Appended to src/ore_deposits.h after every other row, so saved rows
# and spots keep their places. Run after make_resources.py (it only needs spawns.pkl and ui_textures.pkl); re-running
# replaces the row. Then make_row_items.py's two lines for Pins: FOUND are written here too (honey, wax).
import os, pickle, re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
HERE = os.path.dirname(os.path.abspath(__file__))
TEMPLATE = 'LootPickup_Food_Sweets_BeeHive_Wasp'
LABEL = 'Beehive'
NAME_LOCA = 0x64f56e76  # the wild hive's name in the game's text
ITEMS = [(0x0d89ee9b, 'honey'), (0x5682c2ab, 'wax')]  # what it drops (ItemInfo ids)
LINK = 5.0
hives = pickle.load(open(os.path.join(HERE, 'spawns.pkl'), 'rb'))[(True, TEMPLATE)]
icon = bytes.fromhex(dict(pickle.load(open(os.path.join(HERE, 'ui_textures.pkl'), 'rb')))['Prop_Production_T4_Beehive_icon'])

spots, left = [], set(range(len(hives)))
while left:
    stack, group = [left.pop()], []
    while stack:
        i = stack.pop()
        group.append(i)
        near = {j for j in left if sum((a - b) ** 2 for a, b in zip(hives[i], hives[j])) <= LINK * LINK}
        left -= near
        stack += near
    x, y, z = (sum(hives[i][k] for i in group) / len(group) for k in range(3))
    spots.append((round(x), round(z), round(y), len(group)))
spots.sort()
assert sum(s[3] for s in spots) == len(hives)

path = os.path.join(ROOT, 'src', 'ore_deposits.h')
raw = open(path, encoding='utf-8', newline='').read()
nl = '\r\n' if '\r\n' in raw else '\n'
s = raw.replace('\r\n', '\n')

def table(name):  # (start, end) of a table's body
    m = re.search(re.escape(name) + r'\[\](?:\[16\])? = \{', s)
    return m.end(), s.index('};', m.end())

old = re.search(r'constexpr size_t kHivesFirst = (\d+), kHivesCount = 1;\n', s)
if old:  # take the earlier row out
    row = int(old.group(1))
    s = s.replace(old.group(0), '').replace('    WildBeehive,\n', '')
    for name in ('kOreCategory', 'kOreLabels', 'kOreNameLocaIds', 'kOreAreaColors'):
        a, b = table(name)
        s = s[:a] + s[a:b].rpartition(', ')[0] + s[b:]
    a, b = table('kOreIcons')
    s = s[:a] + s[a:b].rstrip('\n').rpartition('\n')[0] + '\n' + s[b:]
    s = re.sub(r'    \{%d, -?\d+, -?\d+, -?\d+, \d+\},\n' % row, '', s)

row = len(re.findall(r'\d+', s[slice(*table('kOreCategory'))]))
for name, value in (('kOreCategory', '6'), ('kOreLabels', '"%s"' % LABEL), ('kOreNameLocaIds', '0x%08xu' % NAME_LOCA), ('kOreAreaColors', '0u')):
    a, b = table(name)
    s = s[:b].rstrip(', ') + ', ' + value + s[b:]
a, b = table('kOreIcons')
s = s[:b] + '    {%s},\n' % ', '.join('0x%02x' % c for c in icon) + s[b:]
s = s.replace('    Count\n};', '    WildBeehive,\n    Count\n};', 1)
s = re.sub(r'(constexpr size_t kCapsulesFirst = \d+, kCapsulesCount = 1;\n)', r'\g<1>constexpr size_t kHivesFirst = %d, kHivesCount = 1;\n' % row, s, count=1)
start = s.index('constexpr OreDeposit kOreDeposits[kOreDepositCount] = {')
end = s.index('\n};', start) + 1
s = s[:end] + ''.join('    {%d, %d, %d, %d, %d},\n' % ((row,) + p) for p in spots) + s[end:]
total = len(re.findall(r'^    \{', s[start:s.index('\n};', start)], re.M))
s = re.sub(r'kOreDepositCount = \d+;', 'kOreDepositCount = %d;' % total, s, count=1)
open(path, 'w', encoding='utf-8', newline='').write(s.replace('\n', nl))

path = os.path.join(ROOT, 'src', 'row_items.h')
raw = open(path, encoding='utf-8', newline='').read()
nl = '\r\n' if '\r\n' in raw else '\n'
s = re.sub(r'    \{\d+, 0x[0-9a-f]+u\}, // %s \(\w+\)\n' % LABEL, '', raw.replace('\r\n', '\n'))
end = s.rindex('};')
s = s[:end] + ''.join('    {%d, 0x%08xu}, // %s (%s)\n' % (row, item, LABEL, what) for item, what in ITEMS) + s[end:]
open(path, 'w', encoding='utf-8', newline='').write(s.replace('\n', nl))
print('row %d: %d hives on %d trees; %d spots in all' % (row, len(hives), len(spots), total))
