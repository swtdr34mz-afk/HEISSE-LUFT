# HANDOFF - HEISSE LUFT (tenor saxophone, solo)

## State
- Plugin (VST3/AU/LV2/Standalone, code Hslf) runs. First PR from `test/first-sound`, labels `test` + `hold`: Windows only, to listen to.
- Released: nothing. The first release has to be 1.0 (`[major]` stands in CHANGES.md).

## Decided
- One instrument, one line, dark and smoky. Low notes as fat as HEILANDZACK's. Sound of example 2 approved.
- Real recordings (VCSL tenor saxophone, CC0), the playing is computed. Never send the original recordings.
- Look approved: close-up in satin silver and gold, framed deck of bowed metal, engine turned ring round PUMPE. Rejected: neon sign,
  rainy night, whole instrument, vines, waves all over the deck.
- ROOM: dry, the room (middle), a city (top; `City` in room.h). NIGHT RAIN (the fourth sound, wanted) is the slow, singing film-noir one; public texts name no film.
- Examples: ONE file at a time, single and bound notes, say what is before and after.

## Code
- `dsp/player.h` (the player), `dsp/room.h` (room by convolution, echo, guard), `dsp/notes.inc` + `res/notes/*.flac` made by `tools/bake.py`.
- SAG (`Player::sag`, `later()` in the processor; remembered on the computer) and TAPE (`dsp/tape.h`), both as in HEILIGS BLECHLE.
- `tools/sax.py`: the offline original. `tools/demo3.py`, `demo4.py` (NIGHT RAIN), `cmp.py [-t]`: engine against it, tuning at three rates.
- `src/`: processor, editor (knob bodies lie in panel.jpg, code turns only line and scratches; lights come out of lit.jpg; keys are mixed
  from three pictures, `Works::fingers` is the fingering). MPE is switched in the display's menu.
- Test: `cmake -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release -DHL_TOOLS=ON -DHL_FORMATS=VST3`, target `hl_test [picture dir]`.
- Pictures: `tools/design/frames.sh OUT` (half an hour), then `assets.py OUT`. `pip install bpy pillow`. The layout stands twice: front.py, PluginEditor.cpp.
- Recordings again: sparse clone of github.com/sgossner/VCSL, folder `Aerophones/Reed Aerophones/Tenor Saxophone`, `SAX_REF=<folder>`
  (file names are one octave low).

## Open
- Not checked by hand: a DAW, Windows, Mac, an MPE keyboard.
- Independent check done on 24 Dec 2026, what it found is fixed. Website card and manual are ready in the website repo, branch `heisse-luft`.

## Next
1. Verdict on test version 3 (SAG, TAPE). 2. Take `test` and `hold` off, the PR out of draft: 1.0 follows by itself. 3. When all files are in the release: merge the website branch, look at card, picture and the Discord post.
