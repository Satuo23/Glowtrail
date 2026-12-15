# Asset notes

All assets needed to play are included. The sky panorama, glider, eggs, islands, bubbles, sky companions, six clearings, cottage and its furnishings, garden, animal friends, trees, landmarks, river scenes, fox poses, island, log, sign, water lilies and firefly were generated for this game with OpenAI image generation. The interface shapes are drawn by the project's SVG generator. The game uses the Fredoka typeface by the Fredoka Project Authors and Microsoft Fluent Emoji distributed by LobeHub. See the SIL Open Font License and MIT notices in Content/Trail. The music and sound effects are synthesized by pack_audio.py.

The voice clips were generated locally with Piper using the en_US-ljspeech-high voice trained on the public-domain LJ Speech dataset. The model and synthesis software are not included or needed to play. The game stores no microphone input. Individual clips have not all been checked by a human.

## Optional regeneration

These scripts are for authoring. Run them from the project root. Use a scratch directory outside the project for third-party build inputs.

- Prepare the font and art with Python 3.12, fontTools, Pillow, CairoSVG and ImageMagick. Place [Fredoka](https://github.com/google/fonts/tree/main/ofl/fredoka)'s variable TTF at `scratch/Fredoka.ttf`. Extract [@lobehub/fluent-emoji-3d](https://www.npmjs.com/package/@lobehub/fluent-emoji-3d) 1.1.0 under `scratch/package/assets`.
- For narration, use piper-tts 1.9.1, NumPy, ONNX Runtime and SciPy. Put [the public LJ Speech voice](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/ljspeech/high) and its matching .onnx.json in the same scratch directory.
- The word fields in words.txt are separated by vertical bars. They are the word, picture, two distractors, sentence template with a tilde for the word, riddle, three-word sentence, and three beginning choices with the correct one first. The text renderer uses printable ASCII. The emoji field names the separate picture.

```sh
python Tools/explore_data.py
python Tools/sky_data.py
python Tools/prepare.py ../scratch
python Tools/voices.py ../scratch/en_US-ljspeech-high.onnx ../scratch/audio
python Tools/pack_audio.py ../scratch/audio
bash Tests/run.sh
bash Tools/build_web.sh
```

Rebuild Unreal after changing generated files. The bank contains 1,031 clips including 595 river clips, nine synthesized sound and music clips, 252 story-maker phrases, 160 clips for exploration, errands, treasures and home, and 15 cues for flight, hatching and the market. The playback table uses little-endian offsets and 16 kHz mono samples.
