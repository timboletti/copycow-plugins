#pragma once
// Hinweise beim Drueberfahren. Englisch, hoechstens etwa 120 Zeichen: sagen, was man hoert.
namespace tips {
struct Sound { const char *what, *harmo, *timbre, *morph, *blend; };
// Reihenfolge wie kSoundNames
inline const Sound sound[24] = {
 { "A saw through a filter, the classic synth voice.", "Resonance: from soft to squealing.", "Opens the filter. Left is dark.", "Goes from saw to pulse. Both ends add a sub an octave below.", "Fades to the part above the filter: thin and airy." },
 { "Two oscillators, slightly apart.", "Pulls the two oscillators apart, up to fixed intervals.", "Shapes the first one: thin pulse, square, then a hard edge.", "Shapes the second one, from narrow to full saw.", "Fades to a hard sync sound. TIMBRE makes it scream." },
 { "Bent sine waves, glassy like an early digital synth.", "Pitch of the bright overtones.", "How strongly the wave is bent. Left is a pure tone.", "Makes the bend lopsided, so it gets sharper.", "Fades to a rougher version whose overtones run free." },
 { "A wave folded over itself, metallic and growly.", "Which shape the folder uses, from round to harsh.", "How often the wave folds. Left is soft.", "Makes the wave lopsided, which adds even overtones.", "Fades to a different fold, starting from a pure sine." },
 { "Scans through tables of drawn waves.", "Picks the bank of waves.", "Moves through the bank in one direction.", "Moves through the bank in the other direction.", "Fades to a crushed, lo-fi copy of the wave." },
 { "Old game console: square waves running through chords.", "Which chord it runs through.", "The order of the notes, one note per hit.", "Width of the square, then a hard sync edge.", "Fades from the running notes to a bass note below." },
 { "Two sines, one shakes the other. Bells, basses, clangs.", "Pitch ratio of the two sines: some are clean, some clang.", "How bright and metallic it gets. Left is a pure sine.", "Feedback: from clean to noisy.", "Fades to a sine an octave below." },
 { "Six-operator FM basses from a DX7 bank.", "Picks one of the 32 voices in the bank.", "Brightness of the voice.", "Stretches the envelopes: from short to long.", "Fades to a sine an octave below." },
 { "Six-operator FM keys from a DX7 bank.", "Picks one of the 32 voices in the bank.", "Brightness of the voice.", "Stretches the envelopes: from short to long.", "Fades to a sine an octave below." },
 { "Six-operator FM bells from a DX7 bank.", "Picks one of the 32 voices in the bank.", "Brightness of the voice.", "Stretches the envelopes: from short to long.", "Fades to a sine an octave below." },
 { "Builds the tone out of single overtones, like an organ.", "How many groups of overtones you hear.", "Which overtones stand out, from low to high.", "From a wide mix to a few clear overtones.", "Fades to an organ: only the overtones of its drawbars." },
 { "Walks in circles over a hilly landscape and plays its outline.", "Changes the landscape.", "How far it walks. Wider is brighter.", "Moves the path to another spot.", "Fades to a sharper version, bent once more." },
 { "Seventies string machine, playing whole chords.", "Which chord it plays.", "Darker to the left, brighter to the right.", "Mixes the registers, like the switches on an organ.", "Leans towards the other half of the chord notes." },
 { "Four voices that always play a chord.", "Which chord it plays.", "Turns the chord over, so other notes come out on top.", "Changes the waves, from soft to buzzy.", "Fades from the whole chord to its root note." },
 { "A swarm of small voices around your note.", "How far the voices stray from your note. Left is in tune.", "How many grains per second.", "Length of the grains: short is grainy, long is a cloud.", "Fades from a swarm of saws to a swarm of soft sines." },
 { "Two peaks like a mouth holding a vowel.", "Distance between the two peaks.", "Where the peaks sit, like opening the mouth.", "Width and shape of the peaks.", "Fades to a second circuit with one sharp peak." },
 { "A speaking machine, somewhere between moo and robot.", "The kind of speech: vowels, old computer, whole words.", "Size of the mouth, from giant to mouse.", "Which vowel or word it says.", "Fades to the bare voice, before the mouth shapes it." },
 { "A plucked string, or fence wire.", "From a clean string to stiff wire.", "How hard and bright it is plucked.", "How long the string rings.", "Fades to just the pluck, without the string." },
 { "Struck metal, wood or glass.", "The material: from wood to metal to glass.", "How hard and bright it is hit.", "How long it rings.", "Fades to just the knock, without the ringing." },
 { "Kick drum, analog style.", "Punch of the attack, then distortion.", "Brightness of the kick.", "How long the kick booms.", "Fades to a second kick, tighter and more modern." },
 { "Snare drum, analog style.", "From drum skin to snare wires.", "Tone of the drum skin.", "How long the snare rings.", "Fades to a second snare, tighter and more modern." },
 { "Hi-hat, analog style.", "From metallic to noisy.", "From full to thin and bright.", "From closed to open.", "Fades to a second hi-hat with a more metallic ring." },
 { "Random drops: rain, hail, crackle.", "How far the drops scatter in pitch.", "How many drops fall.", "Left smears them like an echo, right makes them ring.", "Fades to the dry clicks, without the ringing." },
 { "Filtered noise: wind, sea, breath.", "The filter: low, middle or high part of the noise.", "Grain of the noise, from crunchy to smooth.", "Resonance: right it starts to whistle a note.", "Fades to two narrow bands of the noise." } };

inline const char* const shapes[13] = { "Smooth up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "A new random value every round.", "Drifts slowly between random values.", "Follows how loud TRI-MOO is.",
 "Jumps up on every hit of any cow, then falls. RATE sets how fast.", "A new random value on every hit.", "Jumps up when BULL hits, then falls. RATE sets how fast.", "Jumps up when COW hits, then falls. RATE sets how fast.", "Jumps up when CALF hits, then falls. RATE sets how fast." };
}
