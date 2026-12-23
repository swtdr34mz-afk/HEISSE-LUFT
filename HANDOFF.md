# HANDOFF - HEISSE LUFT (tenor saxophone, solo)

Branch `test/first-sound`, no PR yet; `main` holds only the workflows.

## Decided
- One instrument, solo. Dark, smoky, night. One big knob PUMPE = breath, from a whisper to growl; also aftertouch, CC2, MPE.
- After two rounds of listening: decide whether the way is right.
- Real recordings as the source from the start (brass soloists that were computed were rejected in HEILIGS BLECHLE).
- Examples: ONE file at a time, single and bound notes, say what is where. Never send the original recordings.

## State
- `tools/sax.py`: the player, offline (Python). `tools/demo1.py`: example 1. No plugin yet.
- Source: VCSL "Tenor Saxophone/Non-Vibrato", CC0: every second semitone 44..88, two strengths. File names are one octave low.
  Fetch: sparse clone of github.com/sgossner/VCSL, folder `Aerophones/Reed Aerophones/Tenor Saxophone`, then `SAX_REF=<folder>`.
- A phrase is one breath: one pitch curve, one breath curve; each recording enters in phase with the sounding wave. Two colours per
  note (dark / bright) are mixed by the breath. Jaw vibrato comes late. Air is -26 dB (soft) .. -43 dB (loud) under the tone.
- Measured: held notes within 2 cents, no clicks, -34 dB above 5 kHz. Not judged by ear yet.

## Next
1. Verdict on example 1. 2. Port the player to C++. 3. Plugin shell from PUSTEKUCHEN, then the panel.
