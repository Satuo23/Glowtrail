"""Bake offline speech from a local LJ Speech Piper model. Run from the project root."""
import json, sys, pathlib, time
import numpy as np
from scipy.signal import resample_poly
from piper_tts import PiperVoice, SynthesisConfig
import onnxruntime as ort
from piper_tts.config import PiperConfig
P = pathlib.Path
model = sys.argv[1]
out = P(sys.argv[2])
out.mkdir(exist_ok=True)
options = ort.SessionOptions()
options.intra_op_num_threads = 3
voice = PiperVoice(ort.InferenceSession(model, options), PiperConfig.from_dict(json.loads(P(model+'.json').read_text())))
texts = []
for row in P('Tools/words.txt').read_text().splitlines():
    word,pic,others,frame,clue,sentence,letters = row.split('|')
    texts += [word.capitalize() + '.',frame.replace('~',word),clue,sentence]
texts += P('Tools/story.txt').read_text().splitlines()
texts += ['Tap the word that matches my picture.', 'Find the missing sound.', 'Solve my riddle.', 'Tap the words in order.', 'Choose a little magic!', 'Tap a word to hear it.', 'All six rivers are glowing! You brought the lights home.']
texts += [s+'.' for s in 'Rain Snow Stars Bees Owls Bats Leaves Flowers Bubbles Hearts Music Sparks'.split()]
# The story maker combines recorded phrases in time with the action.
nouns=[row.split('|')[0] for row in P('Tools/words.txt').read_text().splitlines()]
texts+=['The '+word+',' for word in nouns]+['Pip,','Glow,']
texts+=['jumps over,','carries,','chases,','hides behind,','spins around,','bounces on,','shrinks,','juggles,']
texts+=['the '+word+'.' for word in nouns]+['Pip.','Glow.']
texts+=P('Tools/world_voice.txt').read_text().splitlines()
texts+=P('Tools/sky_voice.txt').read_text().splitlines()
cfg = SynthesisConfig(length_scale=1.10,noise_scale=0.38,noise_w_scale=0.3,volume=.89)
start=time.time()
for i,t in enumerate(texts):
    dest = out/(str(i)+'.pcm')
    if dest.exists() and (dest.with_suffix('.txt')).read_text()==t: continue
    audio = np.concatenate([chunk.audio_float_array for chunk in voice.synthesize(t, syn_config=cfg)])
    audio=resample_poly(audio,320,441)
    cut = np.where(np.abs(audio)>0.018)[0]
    audio = audio[max(0,cut[0]-1100):cut[-1]+2200]
    dest.write_bytes((np.clip(audio,-1,1)*31000).astype('<i2').tobytes())
    dest.with_suffix('.txt').write_text(t)
    if i%25==0: print(i,t,round(time.time()-start,1),flush=True)
print(len(texts),'finished')
