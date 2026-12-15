"""Assemble a compact 16 kHz mono bank, including a tiny original music-box score."""
import numpy as np
from pathlib import Path as P
import struct,sys
fs=16000
def tone(notes, duration, fade=5, amplitude=.28):
    t=np.arange(int(fs*duration))/fs
    track=t*0
    for when,f,g in notes:
        z=np.maximum(0,t-when)
        a=np.minimum(1,z*130)*np.exp(-z*fade)
        p=2*np.pi*z*(f+g*z)
        track+=amplitude*a*(np.sin(p)+.23*np.sin(2.007*p)+.12*np.sin(3.018*p))
    return track*np.minimum(1,(duration-t)*10)
notes=[(0,590,0),(.08,880,0),(.18,1175,0)]
sounds=[tone([(0,420,0)],.24,16),tone([(0,255,840)],.43,6),tone(notes,.83,5),
        tone([(0,220,-160),(.11,300,-180)],.54,7,.22),tone([(0,455,0),(.05,586,0)],.32,11,.17),
        tone([(i*.105,f,0) for i,f in enumerate([392,494,587,784,988,1175])],1.7,3,.2),
        tone([(0,988,0),(.07,1480,0),(.15,1975,0)],1,6,.15),tone([(0,401,800)],.23,14)]
melody=[]
for i,chord in enumerate([[55,62,71,74],[52,59,67,71],[48,55,64,67],[50,57,62,69],[55,62,69,71],[47,54,62,69],[48,55,64,71],[50,57,66,69]]):
    for j,idx in enumerate([0,1,2,3,1,2]):
        melody.append((i*4.5+j*.64,440*2**((chord[idx]-69)/12),0))
sounds.append(tone(melody,36,1.35,.076))
audio=P(sys.argv[1])
clips=[np.fromfile(audio/f'{i}.pcm','<i2')/32768 for i in range(595)]+sounds+[np.fromfile(audio/f'{i}.pcm','<i2')/32768 for i in range(595,1022)]
def encode(x):
    return np.uint8(128+np.rint(127*np.sign(x)*np.log1p(255*np.minimum(1,np.abs(x)))/np.log(256)))
def value(k):
    return int(32767*np.sign(k-128)*(256**(min(127,abs(k-128))/127)-1)/255)
pos=512+4*(len(clips)+1)
with open('Content/Trail/sounds.bin','wb') as f:
    f.write(struct.pack('<256h',*[value(i) for i in range(256)]))
    for clip in clips:
        f.write(struct.pack('<I',pos));pos+=len(clip)
    f.write(struct.pack('<I',pos))
    for clip in clips:f.write(encode(clip).tobytes())
print(len(clips),pos,'bytes')

P('Source/Glowtrail/Durations.inl').write_text('// Story maker clip lengths at 16 kHz\nstatic constexpr float Durations[] = {'+', '.join(f'{len(x)/16000:.4f}f' for x in clips[604:856])+'};\n')
with P('Source/Glowtrail/Durations.inl').open('a') as f:
    f.write('static constexpr float Completion[] = {'+', '.join(f'{len(clips[i])/16000:.4f}f' for i in range(1,480,2))+'};\n')
