"""Generate the data and narration script for the connected adventure."""
from pathlib import Path as P
import json
def rows(name):
    return [row.split('|') for row in P('Tools/'+name+'.txt').read_text().splitlines()]
words=[row[0] for row in rows('words')]
friends=['Poppy','Hazel','Sunny','Maple','Pebble','Ember']
tasks=rows('errands')
locks=rows('locks')
assert len(tasks)==len(locks)==36
q=json.dumps
lines=[]
with P('Source/Glowtrail/Quests.inl').open('w') as f:
    print('// Generated from Tools/errands.txt and Tools/locks.txt\nstatic constexpr Errand Errands[] = {',file=f)
    for i,(word,clue,thanks) in enumerate(tasks):
        back=f'Bring the {word} to {friends[i//6]}.'
        lines.extend([clue,back,thanks])
        print('    {'+str(words.index(word))+', '+', '.join(map(q,(clue,back,thanks)))+'},',file=f)
    print('};\nstatic constexpr Lock Locks[] = {',file=f)
    for order,clue in locks:
        ids=[words.index(x) for x in order.split()]
        assert len(ids) in (2,3) and len(set(ids))==len(ids)
        lines.append(clue)
        print('    {{'+', '.join(map(str,ids+[-1]*(3-len(ids))))+'}, '+q(clue)+'},',file=f)
    print('};',file=f)
lines+=['Tap the ground to walk. Find treasures and help your friends!', 'Your friend has a gift for you!', 'The treasure is yours!', 'Follow the story. Tap the words in order.', 'A new gift for your cottage!', 'Tap a gift and then tap a spot in the room.', 'Pick a friend to follow Pip.', 'We found everything! Let us explore another place.']
lines+=['A cozy bed.','A sunshine rug.','A story shelf.','A reading chair.','A teddy bear.','A tea table.','A flower pot.','A telescope.']
P('Tools/world_voice.txt').write_text('\n'.join(lines)+'\n')
print(len(lines),'adventure recordings')
