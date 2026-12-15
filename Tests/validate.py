from pathlib import Path
import json, struct, re
root=Path(__file__).resolve().parent.parent
engine=json.loads((root/'Glowtrail.uproject').read_text())
assert engine['Modules'][0]['Name']=='Glowtrail'
art=root/'Content'/'Trail'
files=re.findall('"([^"]+png)"',(root/'Source/Glowtrail/Art.inl').read_text())
assert len(files)==55
for name in files:
    buf=(art/name).read_bytes()
    assert buf[:8]==b'\x89PNG\r\n\x1a\n'
    assert buf[24]==8
    assert all(x>0 for x in struct.unpack('>II',buf[16:24]))
bank=(art/'sounds.bin').read_bytes()
offsets=struct.unpack_from('<1032I',bank,512)
assert offsets[0]==512+len(offsets)*4 and offsets[-1]==len(bank)
assert all(a<b for a,b in zip(offsets,offsets[1:]))
table=struct.unpack_from('<256h',bank)
assert table[128]==0 and min(table)<-32000 and max(table)>32000
for start,end in zip(offsets,offsets[1:]):
    assert max(bank[start:end])>160
assert (root/'Preview/game.wasm').read_bytes()[:4]==b'\0asm'
print('Verified UE descriptor, 55 texture headers, 1031 indexed audio clips and Wasm header.')
