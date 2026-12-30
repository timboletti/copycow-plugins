# Parameters

364 host parameters, all automatable. Channel parameters exist twice, named CH1 and CH2.

## Channel, original
| ID | Name | Range | Default | MIDI CC | What it does |
| --- | --- | --- | --- | --- | --- |
| `c1_ / c2_mode` | Osc Mode | A  Single, B  FM, C  Mix, D  Mix, hit sweep, E  FM + noise, F  Noise | A  Single | 20 / 102 | A one tone. B one bends the other. C two tones. D two, harder hits start higher. E thin metal. F noise. |
| `c1_ / c2_tune` | Tune | 30.0 Hz to 1.92 kHz | 104 Hz | 21 / 103 | Pitch of both oscillators and the filter with them. Higher tuning also shortens the decay. |
| `c1_ / c2_decay` | Decay | 12 ms to 2.50 s | 295 ms | 22 / 104 | How long the hit rings. |
| `c1_ / c2_width` | Width | 0.0 to 10.0 | 3.5 | 23 / 105 | How far the hit opens the filter. The filter starts high and closes as the hit fades. |
| `c1_ / c2_sweep_speed` | Sweep Speed | 4.00 s to 6.0 ms | 58 ms | 24 / 106 | How fast the pitch travels from TUNE to its final pitch. No effect in mode D. |
| `c1_ / c2_sweep_range` | Sweep Range | 0.00 oct to 5.00 oct | 0.00 oct | 25 / 107 | How far the pitch travels. At zero there is no sweep. No effect in mode D. |
| `c1_ / c2_sweep_dir` | Sweep Direction | Up, Down | Down | 26 / 108 | Direction of the pitch sweep. |
| `c1_ / c2_lfo_speed` | LFO Speed | 0.40 Hz to 50.0 Hz | 4.5 Hz | 27 / 109 | LFO rate. Also decides which pitches S/H catches. |
| `c1_ / c2_lfo_depth` | LFO Depth | 0.0 st to 24.0 st | 0.0 st | 28 / 110 | How far the LFO moves the pitch. At zero it is off. |
| `c1_ / c2_lfo_wave` | LFO Wave | Square, Triangle | Triangle | 29 / 111 | Square jumps between two pitches, triangle glides. |
| `c1_ / c2_sh` | Sample & Hold | Off to On | Off | 30 / 112 | Each hit catches the LFO where it is and holds that pitch. Works with DEPTH at zero, too. |
| `c1_ / c2_output` | Output | -inf dB to 4.1 dB | -2.1 dB | 31 / 113 | Channel level. |
| `c1_ / c2_sense` | Sensitivity | 0.0 to 10.0 | 5.0 | | Trigger input sensitivity. Low: only hard hits get through. High: every hit is a full hit. |
| `c1_ / c2_mute` | Mute | Off to On | Off | 80 / 81 | Channel on or off. Off: it is silent and the keys leave it alone. Your own presets remember it. |
| `c1_ / c2_pedal` | Tune Pedal | -24.0 st to 24.0 st | 0.0 st | | The original's tune pedal, in semitones. The pitch wheel adds to it. |
| `c1_ / c2_pan` | Pan | -100 % to 100 % | 0 % | | Stereo position. The original is mono: centre. |

## Channel, extras
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `c1_ / c2_osc1_wave` | Wave | Original, Sine, Saw, Square, Fold | Original | Waveform of both oscillators. |
| `c1_ / c2_osc_mix` | Osc Mix | -100 % to 100 % | 0 % | Shifts the balance towards oscillator 1 (left) or 2 (right). Centre keeps the mode's own balance. |
| `c1_ / c2_osc2_detune` | Osc 2 Detune | -24.0 st to 24.0 st | 0.0 st | Moves oscillator 2 away from the mode's own interval. |
| `c1_ / c2_fm` | FM Amount | 0 % to 100 % | 0 % | Extra FM from oscillator 1 to 2, on top of the mode's own. Heard when oscillator 2 sounds. |
| `c1_ / c2_noise` | Noise | 0 % to 100 % | 0 % | Adds noise before the filter in any mode. |

## Global
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `mode_e_source` | Mode E Source | Manual, Circuit | Manual | The owner's manual says mode E contains noise, circuit analyses say it does not. Pick one. |
| `master` | Master | -inf dB to 12.0 dB | 0.0 dB | Output level of the plugin. |
| `note1` | Channel 1 Note | C-2 to G8 | C1 | MIDI note that hits channel 1. |
| `note2` | Channel 2 Note | C-2 to G8 | D1 | MIDI note that hits channel 2. |
| `note_both` | Both Channels Note | C-2 to G8 | C#1 | MIDI note that hits both channels together. |
| `midi_ch` | MIDI Channel | Omni to 16 | Omni | MIDI channel the plugin listens to. |
| `bend` | Pitch Wheel Range | 0 st to 24 st | 12 st | Range of the pitch wheel, which acts as the tune pedal. |
| `keys` | Drum Notes | Drums + keys, Keys only | Keys only | DRUMS + KEYS: the three notes on the right each hit their own channel. KEYS ONLY: every key plays melodically. |
| `play` | Play Channel | 1, 1 + 2, 2 | 1 + 2 | Which channel the keys play. Switching a channel on at the panel sets this back to 1 + 2. |
| `voices` | Voices | 1 to 8 | 1 | Voices per channel. 1 is the original behaviour: a new hit takes over the ringing one. |

## MILKSHAKE, modulator 1 (2 to 8 are the same)
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `mod1Shape` | MOD 1 Shape | SINE to DICE | SINE | How this modulator moves. FOLLOW follows the loudness, HIT falls after every hit, DICE rolls a value per hit. |
| `mod1Rate` | MOD 1 Rate | 0 % to 100 % | 59 % | Speed: note values with SYNC, 0.02 to 40 Hz with FREE. For FOLLOW and HIT it is the time to fall. |
| `mod1Depth` | MOD 1 Depth | -100 % to 100 % | 0 % | How far the target moves. In the middle nothing moves. |
| `mod1Target` | MOD 1 Target | TUNE 1 to MOD8 DEPTH | WIDTH 1 | The control that moves. |
| `mod1Sync` | MOD 1 Sync | Free to Sync | Sync | SYNC locks the modulator to the song. |
| `mod1ToTune1` | MOD 1 to TUNE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToDecay1` | MOD 1 to DECAY 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToWidth1` | MOD 1 to WIDTH 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToSweep1` | MOD 1 to RANGE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMix1` | MOD 1 to MIX 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNoise1` | MOD 1 to NOISE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToFm1` | MOD 1 to FM 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPan1` | MOD 1 to PAN 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToTune2` | MOD 1 to TUNE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToDecay2` | MOD 1 to DECAY 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToWidth2` | MOD 1 to WIDTH 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToSweep2` | MOD 1 to RANGE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMix2` | MOD 1 to MIX 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNoise2` | MOD 1 to NOISE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToFm2` | MOD 1 to FM 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPan2` | MOD 1 to PAN 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD1RATE` | MOD 1 to MOD1 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD2RATE` | MOD 1 to MOD2 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD3RATE` | MOD 1 to MOD3 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD4RATE` | MOD 1 to MOD4 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD5RATE` | MOD 1 to MOD5 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD6RATE` | MOD 1 to MOD6 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD7RATE` | MOD 1 to MOD7 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD8RATE` | MOD 1 to MOD8 RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD1DEPTH` | MOD 1 to MOD1 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD2DEPTH` | MOD 1 to MOD2 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD3DEPTH` | MOD 1 to MOD3 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD4DEPTH` | MOD 1 to MOD4 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD5DEPTH` | MOD 1 to MOD5 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD6DEPTH` | MOD 1 to MOD6 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD7DEPTH` | MOD 1 to MOD7 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToMOD8DEPTH` | MOD 1 to MOD8 DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
