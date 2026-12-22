# Placeholder sounds

Every sound is computed: no sample, no licence. Needs Python 3 with numpy and scipy.

```
python3 Tools/Sounds/make_sounds.py               # all of them, about 5 s
python3 Tools/Sounds/make_sounds.py nest_pulse    # one
python3 Tools/Sounds/make_preview.py some/folder  # short mixes, to listen without Unreal
```

- `synth.py`: the kit (noise, tones, struck objects, filters, seamless loops, loudness).
- `sounds.py`: one function per sound; its decorator gives the group, how far it carries, the number of
  variations and whether it loops.
- `make_sounds.py`: writes `SourceArt/Audio/Placeholder/<Group>/*.wav` and `manifest.json`.

A sound always comes out identical, so a change shows in git only for the sounds it touches.
What plays them is in `Content/Python/ship_sounds/table.py` (see `Docs/Sons/README.md`).
