"""Regenerate src/quest_targets.inc from the game's journal and scene loot.
Run from tools/resources with the current spawns.pkl, alongside unique_equipment.py.
"""
from pathlib import Path
import json, os
os.chdir(Path(__file__).resolve().parents[1] / "tools/resources")
# Reuse the resource reader's item registry and hash functions.
exec(Path('make_resources.py').read_text(encoding='utf8').split('ZERO = bytes')[0])

def word(b, p):
    return struct.unpack_from('<I', b, p)[0]

def array(b, p, stride):
    rel, count = struct.unpack_from('<iI', b, p)
    assert count == 0 or 0 <= p+rel <= p+rel+stride*count <= len(b)
    return range(p+rel, p+rel+stride*count, stride)

loot = defaultdict(set)
journals = []
for r in range(resource_keys_cnt):
    key = resource_keys_off+r*32
    t = byq.get(kfc[key+16:key+20])
    if t == 'keen::SceneRandomLootResource':
        _, blob = get_res_guid_and_blob(r)
        for i in array(blob,8,64):
            if word(blob,i+16)>0:
                loot[word(blob,i+4)].add(struct.unpack_from('<3f',blob,i+32))
    if t == 'keen::JournalRegistryResource':
        journals.append(bytes(get_res_guid_and_blob(r)[1]))

def keypos(pt):
    return tuple(round(v,2) for v in pt)

sources = defaultdict(set)
wanted = {keypos(pt) for pts in loot.values() for pt in pts}
for (main,nm),points in spawns.items():
    if not main or not nm.startswith(('Spawnpoint_', 'LootChest_', 'LootPickup_', 'QUEST_Model_')): continue
    for pt in points:
        if keypos(pt) in wanted: sources[keypos(pt)].add(nm)

def source(pt):
    matches = sources[keypos(pt)]
    if len(matches)!=1: return ''
    nm = next(iter(matches)).lower()
    if 'skeleton_elite' in nm: return 'Elite Skeleton'
    if nm.startswith('lootchest_'):
        return ('Locked ' if 'locked' in nm else '') + ('Silver ' if 'silver' in nm else 'Gold ' if 'gold' in nm else 'Wooden ' if 'wood' in nm else '') + ('Sarcophagus' if 'sarcophagus' in nm else 'Chest')
    if nm.startswith('spawnpoint_'): return 'Enemy drop'
    if 'skeleton' in nm: return 'Skeletal remains'
    if 'tools' in nm: return 'Tools'
    if nm.startswith('lootpickup_'): return 'Pickup'
    return ''

# Match the NPC reward portrait to its rescue trigger only on rescue steps.
# Other steps of the same quest may require travel, dialogue or summoning.
hints = json.loads(Path('../../scripts/quest_hints.json').read_text())
rumor_tips = json.loads(Path('../../scripts/rumor_hints.json').read_text())
npc_flags = defaultdict(set)
for r in range(resource_keys_cnt):
    key = resource_keys_off+r*32
    if byq.get(kfc[key+16:key+20]) != 'keen::NpcCollection': continue
    b = bytes(get_res_guid_and_blob(r)[1])
    for a in array(b,0,136):
        if word(b,a+16): npc_flags[b[a+40:a+56]].add(word(b,a+16))

# Match journal conditions to knowledge triggers attached to individual chests.
# The map label can be several floors above the actual container.
def chest_triggers():
    names = {}
    for r in bundles.get(0x39768775, []):
        guid, blob = get_res_guid_and_blob(r)
        name = bytes(blob[i] for i in array(blob,0,1))
        if name.startswith(b'LootChest_'):
            names[bytes(guid)] = name
    triggers = {t[h] for t in types if t['qual'].endswith('SceneKnowledgeTrigger')
                for h in ('ihash','qhash')}
    result = defaultdict(set)
    for r in bundles.get(0x6d579599, []):
        guid, blob = get_res_guid_and_blob(r)
        if bytes(guid) != bytes.fromhex('dbea9f50604c5f429c7cdeeefd9b6920'): continue
        data = bytes(blob)
        templates = array(data,0,16)
        indices = array(data,0x84,1)
        components = array(data,0x3c,12)
        for pos, link in zip(array(data,0x18,20),array(data,0x34,4)):
            w = struct.unpack_from('<7H',data,pos)
            if w[0]>=len(templates): continue
            base = templates[w[0]]
            if data[base:base+16] not in names: continue
            idx = struct.unpack_from('<H',data,link+2)[0]
            if idx+2>=len(indices): continue
            count,start = struct.unpack_from('<BH',data,indices[idx])
            for c in components[start:start+count]:
                if word(data,c) not in triggers: continue
                offset = c+4+struct.unpack_from('<i',data,c+4)[0]
                for op in range(8):
                    flag = word(data,offset+16*op+4)
                    if flag:
                        result[flag].add(tuple(w[i]+w[i-1]/65536 for i in (2,4,6)))
    return result

chests = chest_triggers()

# Resolve only reviewed template names within the journal marker's search
# area. Do not substitute a nearby unrelated chest, clue or creature.
from math import dist
marker_positions = defaultdict(set)
note_titles = {}
component_names = {t[h]:t['qual'] for t in types for h in ('ihash','qhash')}
for resource in bundles.get(0x39768775, []):
    _, blob = get_res_guid_and_blob(resource)
    name = bytes(blob[i] for i in array(blob,0,1)).decode('utf8','replace')
    if (True,name) not in spawns: continue
    for c in array(blob,0x10,12):
        kind = component_names.get(word(blob,c))
        if kind not in ('keen::ecs::MapMarker','keen::ecs::LoreReading'): continue
        start = c+4+struct.unpack_from('<i',blob,c+4)[0]
        if kind=='keen::ecs::MapMarker':
            marker_positions[fnv(blob[start:start+16])].update(spawns[True,name])
        elif word(blob,c+8)>=32 and any(blob[start+16:start+32]):
            note_titles[name] = fnv(blob[start+16:start+32])

def resolve_placement(marker, spec):
    anchor, = marker_positions[marker]
    if 'deposit' in spec:
        name = spec['deposit']
        data = Path('../../src/ore_deposits.h').read_text(encoding='utf8')
        labels = json.loads('['+data.split('constexpr const char* kOreLabels[] = {')[1].split('};')[0]+']')
        region = data.split('constexpr OreDeposit kOreDeposits')[1].split('};')[0]
        deposits = (map(int,line.split(',')) for line in re.findall(r'{([0-9, ]+)}',region))
        candidates = [(x,y,z) for row,x,z,y,count in deposits if row==labels.index(name)]
        title = 0
    else:
        name = spec['scene']
        candidates = spawns[True,name]
        title = note_titles.get(name,0)
    nearby = [pt for pt in candidates if dist(anchor,pt)<=spec['radius']]
    assert len(nearby)==1, (name,marker,nearby)
    return title,nearby[0],spec.get('label',name if 'deposit' in spec else '')

def quest_row(b,quest,e,index,marker):
    label,tip,target = hints['%08x'%word(b,e)]
    assert re.sub('<[^>]+>', '', english.get(word(b,e+4),'')).strip()==label, label
    kid = word(b,e+16)
    loc,pt = 0,(0,0,0)
    # The first condition is often how this step was unlocked. Only use
    # a knowledge flag as a destination when it identifies the goal itself.
    if isinstance(target,dict) and ('notes' in target or 'items' in target):
        parts = []
        for key in target.get('notes',target.get('items')):
            flag = int(key,16)
            if 'notes' in target:
                loc,pt = 0,(0,0,0)  # QuestSpot looks up the note by knowledge.
            else:
                pt, = loot[flag]
                loc = fnv(itemsById[flag][1])
            parts.append((marker,word(b,quest+8),index,word(b,e+4),loc,*pt,'',flag,tip,False))
        alternatives.extend(parts[1:])
        return parts[0]
    if isinstance(target,dict):
        if 'loot' in target:
            item = int(target['loot'],16)
            pt, = loot[item]
            loc,kind = fnv(itemsById[item][1]),source(pt)
            assert kind, (label,item)
        else:
            loc,pt,kind = resolve_placement(marker,target)
        return marker,word(b,quest+8),index,word(b,e+4),loc,*pt,kind,0,tip,False
    # Riverreach reuses the town and mill labels. The journal flags
    # describe progression, while the scene holds the actual machinery.
    if word(b,quest+8)==0x187731f8 and index in (0,1,2,3):
        if index==2:
            gates=sorted(p for p in spawns[True,'prop_door_small_watergate_02_trigger']
                         if 6000<p[0]<6025 and 4825<p[2]<4835)
            assert len(gates)==3
            loc,pt=0x345d47ea,gates[1]
        else:
            pt,=spawns[True,'LootPickup_NPC_alchemist_improvedGrinder_millstone']
            loc=0x3ab8d728 if index==3 else 0x6f10de0c
        # These flags unlock journal stages. Knowing Riverreach does
        # not mean the player has already retrieved the millstone.
        return marker,word(b,quest+8),index,word(b,e+4),loc,*pt,'',0,tip,False
    # The Oasis repeats its final treasure flag on every leg. The first
    # two marker circles lead to the NEXT camp's note, not the prior clue.
    if word(b,quest+8)==0x00eedacf and index<2:
        entries=array(b,quest+24,72)
        assert word(b,e+28)==0xa366458b
        kid=word(b,entries[index+1]+16)
        assert kid==(0x72454dab,0x6aa49864)[index]
    elif target=='finish':
        kid = word(b,e+28)
    elif target=='soul':
        assert word(b,quest+40)
        icon = quest+36+struct.unpack_from('<i',b,quest+36)[0]
        flags = npc_flags[b[icon:icon+16]]
        assert len(flags)==1, (label, flags)
        kid = next(iter(flags))
    elif target=='loot':
        kid = word(b,e+28)
        assert len(loot[kid])==1
        loc,pt = fnv(itemsById[kid][1]),next(iter(loot[kid]))
    else:
        flags = {flag for flag in (kid,word(b,e+28)) if flag in chests}
        if len(flags)==1 and len(chests[next(iter(flags))])==1:
            kid = next(iter(flags))
            pt = next(iter(chests[kid]))
            return marker,word(b,quest+8),index,word(b,e+4),0,*pt,'Chest',kid,tip,False
        kid = 0  # No verified object for travel, crafting or area objectives.
    return marker,word(b,quest+8),index,word(b,e+4),loc,*pt,source(pt) if loc else '',kid,tip,False

alternatives = []
modes = {}
rows = []
for b in journals:
    for quest in array(b,0,44):
        for index,e in enumerate(array(b,quest+24,72)):
            marker = word(b,e+12)
            if marker:
                row = quest_row(b,quest,e,index,marker)
                spec = hints['%08x'%word(b,e)][2]
                if isinstance(spec,dict) and 'mode' in spec:
                    modes[row[:3]] = spec['mode']
                rows.append(row)
    # Lore collections can also own a quest marker. Match their title
    # against the live quest before using an entry from this table.
    for group in array(b,8,32):
        for index,e in enumerate(array(b,group+24,72)):
            marker = word(b,e+12)
            if marker:
                rows.append((marker,word(b,group+8),index,word(b,e+4),0,0,0,0,'',word(b,e+16),'',True))
    for cat in array(b,16,12):
        for group in array(b,cat+4,52):
            for e in array(b,group+12,60):
                item = word(b,e+4)
                loc = fnv(itemsById[item][1]) if item in itemsById else 0
                pts = loot[item]
                pt = next(iter(pts)) if len(pts)==1 else (0,0,0)
                for h in array(b,e+52,40):
                    marker = word(b,h+32)
                    if marker:
                        tip = '' if pt[1] else rumor_tips['%08x'%word(b,h+28)]
                        rows.append((marker,0,0,word(b,h+24),loc,*pt,source(pt),item,tip,False))

rows = sorted(dict.fromkeys(rows),key=lambda r:r[0])
assert rows and any(r[0]==0x772dd2c3 and r[8]=='Elite Skeleton' for r in rows)
lines = ['// Generated by quest_targets.py. Journal and item text are localization IDs.']
def initializer(row):
    marker,title,index,obj,item,x,y,z,kind,knowledge,tip,lore = row
    suffix = ', '+json.dumps(tip)+', '+str(lore).lower() if tip or lore else ''
    if (marker,title,index) in modes and not lore:
        suffix += ', '+str(modes[marker,title,index])
    return (f'{{0x{marker:08x}u,0x{title:08x}u,{index},0x{obj:08x}u,0x{item:08x}u,{x:.3f}f,{y:.3f}f,{z:.3f}f,{json.dumps(kind)},0x{knowledge:08x}u{suffix}}},')
lines.extend(map(initializer,rows))
Path('../../src/quest_parts.inc').write_text('// Additional objects for multi-part steps. Generated by quest_targets.py.\n'+'\n'.join(map(initializer,alternatives))+'\n',encoding='utf8')
Path('../../src/quest_targets.inc').write_text('\n'.join(lines)+'\n',encoding='utf8')
print(len(rows),'entries,',len({r[0] for r in rows}),'markers,',len({r[0] for r in rows if r[6]}),'with loot positions')
