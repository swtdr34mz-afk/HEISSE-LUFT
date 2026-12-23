# HANDOFF - HEISSE LUFT (tenor saxophone, solo)

Branch `test/first-sound`, no PR yet; `main` holds only the workflows.

## Decided
- One instrument, solo. Dark, smoky, night. One big knob PUMPE = breath, from a whisper to growl; also aftertouch, CC2, MPE.
- After two rounds of listening: decide whether the way is right.
- Real recordings as the source from the start (brass soloists that were computed were rejected in HEILIGS BLECHLE).
- Examples: ONE file at a time, single and bound notes, say what is where. Never send the original recordings.

## Verdicts
- Round 1 (example 1): "sounds nice". Wanted: low notes as fat as HEILANDZACK's, and the engine far more intense ("ten times").
- Round 2 (example 2): approved ("ok good"), go on to the panel.

## State
- `tools/sax.py`: the player, offline (Python). `sax_round1.py`: the first version, for before/after (`demo2.py`). No plugin yet.
- Source: VCSL "Tenor Saxophone/Non-Vibrato", CC0: every second semitone 44..88, two strengths. File names are one octave low.
  Fetch: sparse clone of github.com/sgossner/VCSL, folder `Aerophones/Reed Aerophones/Tenor Saxophone`, then `SAX_REF=<folder>`.
- A phrase is one breath: one pitch curve, one breath curve; each recording enters where its wave fits best. Two colours per note
  (dark / bright) are mixed by the breath.
- Round 2: `ground()` = first two overtones held at one height on every low key + a still tone an octave below, in step (fades out
  above 51..62), outside the drive. `tube()` = warm valve, 4x oversampled. Mouth (moving 420-700 / 950-1700 Hz), bite at the start,
  growl with flutter, key felt, breath before a phrase, larger dark room and one echo.
- Measured round 2: 75-200 Hz of the low notes from -7..-24 dB to -1..-7 dB, low keys even within about 2 dB, within 3 cents, no clicks.
- Little above 5 kHz on purpose: nothing shrill.

## Panel (draft 2, `docs/look.jpg`, verdict open)
- The window (close-up) is APPROVED: keep it. The deck was too plain and ran into nothing; now: the window's frame around it, satin
  metal bowed like the tube, two gold cuts, slotted screws, an engine turned ring round PUMPE. Tried and dropped: vines, waves all over, clouds.
- Rejected: the whole instrument with a neon sign and a rainy night ("has to be more serious"). Wanted: like FLUEGELSCHLAG and
  NACHTEULE, a close-up of the works is enough, satin silver with polished gold.
- `tools/design/sax.py` (window, 14 x 5.76 units), `front.py` (panel|look, 1500 x 1024), `look.py` puts them together.
  `engrave.py OUT` first (surface of the deck), then `sax.py OUT 200 40` and `front.py OUT 200 40 look` (6 minutes on two cores). `pip install bpy pillow`.
- Knobs: BOTTOM MOUTH AIR GROWL | PUMPE | SCOOP VIBRATO ROOM VOLUME. The 41 lights round PUMPE show the breath.
- Idea for the plugin: the eight cups, touches and palm keys close with the fingering (render them open and closed, mix per key).

## Next
1. Verdict on the look. 2. Port the player to C++. 3. Plugin shell from PUSTEKUCHEN, moving keys, Windows test version (`test`, `hold`).
