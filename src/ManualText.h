/* The offline manual. Once the manual is on the homepage it is made from it, then edit it there. */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "One tenor saxophone, one player, one breath. The notes are real recordings, how they are played is calculated while you play.", "" },
    { 'H', "A sound in 10 seconds", "" },
    { 'R', "STEP 1 Load it", "Put HEISSE LUFT on an instrument track. It's under the maker swtdr34mz." },
    { 'R', "STEP 2 Bind two notes", "Hold a key, press the next one. One breath, two notes. Let go and play again: a new breath." },
    { 'R', "STEP 3 Turn PUMPE", "Down for half breath, up for the roof. Press harder into a held key and he blows harder." },
    { 'H', "The knobs", "" },
    { 'R', "PUMPE", "How hard he blows: tone, bite, loudness and growl hang on it. The lights round it show the breath." },
    { 'R', "BOTTOM", "The weight of the low notes." },
    { 'R', "MOUTH", "How far the mouth moves with every note." },
    { 'R', "AIR", "The breath you hear beside the tone." },
    { 'R', "GROWL", "The throat sings along when you blow hard." },
    { 'R', "SCOOP", "Phrases start from below." },
    { 'R', "VIBRATO", "The jaw, late and on held notes." },
    { 'R', "ROOM", "From dry to an empty room, then to a whole city at night." },
    { 'R', "VOLUME", "The level at the end." },
    { 'H', "Playing it", "" },
    { 'R', "Range", "Best from G sharp 2 up to E 6 on the keyboard (C3 = middle C: G sharp 1 to E 5). Beyond that it stretches." },
    { 'R', "Pressure", "Aftertouch blows harder. A breath controller (CC2) takes over the whole breath. CC11 fades." },
    { 'R', "Mod wheel", "More vibrato." },
    { 'R', "MPE", "On by default: pressure and bend belong to the finger. Switch it in the display's menu." },
    { 'R', "The knobs", "Double click: back to the start value. Shift: fine. Right click: MIDI learn and your DAW's menu." },
    { 'R', "A closer look", "Click a section's name." },
    { 'H', "Good to know", "" },
    { 'R', "Recordings", "Versilian Community Sample Library, CC0." },
    { 'P', "HEISSE LUFT by swtdr34mz.", "" },
    { 0, nullptr, nullptr }
};
