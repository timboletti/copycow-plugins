# Parameters

296 host parameters, all automatable. Channel parameters exist twice, named CH1 and CH2.

## Channel, original
| ID | Name | Range | Default | MIDI CC | What it does |
| --- | --- | --- | --- | --- | --- |
| `c1_ / c2_mode` | Osc Mode | A  Single, B  FM, C  Mix, D  Mix, hit sweep, E  FM + noise, F  Noise | A  Single | 20 / 102 | A one oscillator. B osc 1 bends osc 2. C both mixed. D both mixed, pitch follows how hard you hit. E bent sawtooth, thin metal. F noise only. |
| `c1_ / c2_tune` | Tune | 30.0 Hz to 1.92 kHz | 104 Hz | 21 / 103 | Pitch of both oscillators and the filter with them. Higher tuning also shortens the decay. |
| `c1_ / c2_decay` | Decay | 12 ms to 2.50 s | 295 ms | 22 / 104 | How long the hit rings. |
| `c1_ / c2_width` | Width | 0.0 to 10.0 | 3.5 | 23 / 105 | How far the hit opens the filter. The filter starts high and closes as the hit fades. |
| `c1_ / c2_sweep_speed` | Sweep Speed | 4.00 s to 6.0 ms | 58 ms | 24 / 106 | How fast the pitch travels from TUNE to its final pitch. No effect in mode D. |
| `c1_ / c2_sweep_range` | Sweep Range | 0.00 oct to 5.00 oct | 1.50 oct | 25 / 107 | How far the pitch travels. No effect in mode D. |
| `c1_ / c2_sweep_dir` | Sweep Direction | Up, Off, Down | Off | 26 / 108 | Direction of the pitch sweep. |
| `c1_ / c2_lfo_speed` | LFO Speed | 0.40 Hz to 50.0 Hz | 4.5 Hz | 27 / 109 | LFO rate. Also decides which pitches S/H catches. |
| `c1_ / c2_lfo_depth` | LFO Depth | 0.0 st to 24.0 st | 2.2 st | 28 / 110 | How far the LFO moves the pitch. |
| `c1_ / c2_lfo_wave` | LFO Wave | Square, Off, Triangle | Off | 29 / 111 | Square jumps between two pitches, triangle glides. |
| `c1_ / c2_sh` | Sample & Hold | Off to On | Off | 30 / 112 | Each hit catches the LFO where it is and holds that pitch. Works with the LFO switch off. |
| `c1_ / c2_output` | Output | -inf dB to 4.1 dB | -2.1 dB | 31 / 113 | Channel level. |
| `c1_ / c2_sense` | Sensitivity | 0.0 to 10.0 | 5.0 | | Trigger input sensitivity. Low: only hard hits get through. High: every hit is a full hit. |
| `c1_ / c2_mute` | Mute | Off to On | Off | 80 / 81 | Switches the channel off (the original's mute pedal). Your own presets remember it. |
| `c1_ / c2_pedal` | Tune Pedal | -24.0 st to 24.0 st | 0.0 st | | The original's tune pedal, in semitones. The pitch wheel adds to it. |
| `c1_ / c2_pan` | Pan | -100 % to 100 % | 0 % | | Stereo position. The original is mono: centre. |

## Channel, extras
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `c1_ / c2_osc1_wave` | Osc 1 Wave | Original, Sine, Saw, Square, Fold | Original | Waveform of oscillator 1. |
| `c1_ / c2_osc2_wave` | Osc 2 Wave | Original, Sine, Saw, Square, Fold | Original | Waveform of oscillator 2. |
| `c1_ / c2_osc_mix` | Osc Mix | -100 % to 100 % | 0 % | Shifts the balance towards oscillator 1 (left) or 2 (right). Centre keeps the mode's own balance. |
| `c1_ / c2_osc2_detune` | Osc 2 Detune | -24.0 st to 24.0 st | 0.0 st | Moves oscillator 2 away from the mode's own interval. |
| `c1_ / c2_fm` | FM Amount | 0 % to 100 % | 0 % | Extra FM from oscillator 1 to 2, on top of the mode's own. Heard when oscillator 2 sounds. |
| `c1_ / c2_phase` | Osc Phase | Free, Reset, Random | Free | Free runs like the hardware. Reset makes every hit identical. |
| `c1_ / c2_noise` | Noise | 0 % to 100 % | 0 % | Adds noise before the filter in any mode. |
| `c1_ / c2_attack` | Attack | 0.0 ms to 200 ms | 0.0 ms | Softens the start of the hit. |
| `c1_ / c2_hold` | Hold | 0.0 ms to 500 ms | 0.0 ms | Keeps the hit at full level before it decays. |
| `c1_ / c2_curve` | Decay Curve | -100 % to 100 % | 0 % | Left: snappier. Right: fuller, then a quick stop. |
| `c1_ / c2_gate` | Gate | Off to On | Off | Note-off ends the sound, over the RELEASE time. |
| `c1_ / c2_release` | Release | 2.0 ms to 2.00 s | 60 ms | Fade after note-off. Needs GATE on. |
| `c1_ / c2_penv_amt` | Punch Amount | -48.0 st to 48.0 st | 0.0 st | A second, quick pitch envelope on top of the sweep. |
| `c1_ / c2_penv_time` | Punch Time | 1.0 ms to 500 ms | 20 ms | How long the punch lasts. |
| `c1_ / c2_flt_type` | Filter Type | Off, Low-pass, High-pass, Band-pass | Off | A second filter with resonance, after WIDTH. |
| `c1_ / c2_flt_cut` | Filter Cutoff | 20.0 Hz to 18.00 kHz | 2.00 kHz | Cutoff of the second filter. |
| `c1_ / c2_flt_res` | Filter Resonance | 0 % to 100 % | 20 % | Resonance of the second filter. |
| `c1_ / c2_flt_drive` | Filter Drive | 0 % to 100 % | 0 % | Overdrives the second filter's input. |
| `c1_ / c2_flt_env` | Filter Envelope | -5.00 oct to 5.00 oct | 0.00 oct | How far the hit moves the second filter. |
| `c1_ / c2_lfo2_wave` | LFO 2 Wave | Sine, Triangle, Saw Up, Saw Down, Square, Random | Sine | Waveform of the second LFO. |
| `c1_ / c2_lfo2_rate` | LFO 2 Rate | 0.05 Hz to 200 Hz | 5.0 Hz | Up to 200 Hz, far enough for audio-rate roughness. |
| `c1_ / c2_lfo2_depth` | LFO 2 Depth | 0 % to 100 % | 0 % | Strength of the second LFO. |
| `c1_ / c2_lfo2_dest` | LFO 2 Target | Pitch, Cutoff, FM, Level, Pan | Pitch | What the second LFO moves. |
| `c1_ / c2_lfo2_sync` | LFO 2 Start | Free, On hit | On hit | On hit restarts the LFO with every trigger. |
| `c1_ / c2_sh_mode` | S/H Clock | Hit, LFO speed | Hit | Hit: one pitch per hit, like the hardware. LFO speed: keeps stepping through random pitches during the hit. |
| `c1_ / c2_sh_amt` | S/H Range | 0.00 oct to 3.00 oct | 1.00 oct | How far S/H throws the pitch. |
| `c1_ / c2_drift` | Drift | 0 % to 100 % | 0 % | Slow wandering of both oscillators plus a small difference from hit to hit. |
| `c1_ / c2_sat` | Saturation | 0 % to 100 % | 0 % | Warm drive after the amplifier. |
| `c1_ / c2_clip` | Soft Clip | 0 % to 100 % | 0 % | Shaves the peaks: louder, flatter hits. |
| `c1_ / c2_spread` | Stereo Spread | 0 % to 100 % | 0 % | Widens the channel. Folds back to mono without losses. |

## Global
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `mode_e_source` | Mode E Source | Manual, Circuit | Manual | The owner's manual says mode E contains noise, circuit analyses say it does not. Pick one. |
| `master` | Master | -inf dB to 12.0 dB | 0.0 dB | Output level of the plugin. |
| `stereo` | Stereo Width | 0 % to 200 % | 100 % | Stereo picture of the whole output. 0 % is mono, 100 % leaves it as it is. Above that channel 1 moves left, channel 2 moves right, and a running LFO swings them around. |
| `note1` | Channel 1 Note | C-2 to G8 | C1 | MIDI note that hits channel 1. |
| `note2` | Channel 2 Note | C-2 to G8 | D1 | MIDI note that hits channel 2. |
| `note_both` | Both Channels Note | C-2 to G8 | C#1 | MIDI note that hits both channels together. |
| `midi_ch` | MIDI Channel | Omni to 16 | Omni | MIDI channel the plugin listens to. |
| `velocity` | Velocity Amount | 0 % to 100 % | 100 % | How much velocity counts. 0 % treats every note as a full hit. |
| `bend` | Pitch Wheel Range | 0 st to 24 st | 12 st | Range of the pitch wheel, which acts as the tune pedal. |
| `keys` | Drum Notes | Drums + keys, Keys only | Keys only | Drums + keys: the three notes on the screen always hit their own channel, every other key plays melodically. Keys only: all keys play melodically. Which channel they play is up to the CHANNEL switch. C3 plays the TUNE pitch. |
| `play` | Play Channel | 1, 1 + 2, 2 | 1 + 2 | Which channel the keys play and this plate edits. In the middle: both. The knobs below then move both channels together and keep the distance between them. |
| `voices` | Voices | 1 to 8 | 1 | Voices per channel. 1 is the original behaviour: a new hit takes over the ringing one. |

## MILK-SHAKE, modulator 1 (2 to 8 are the same)
| ID | Name | Range | Default | What it does |
| --- | --- | --- | --- | --- |
| `mod1Shape` | MOD 1 Shape | SINE to DICE | SINE | How this modulator moves. FOLLOW follows the loudness, HIT falls after every hit, DICE rolls a value per hit. |
| `mod1Rate` | MOD 1 Rate | 0 % to 100 % | 53 % | Speed: note values with SYNC, 0.02 to 40 Hz with FREE. For FOLLOW and HIT it is the time to fall. |
| `mod1Depth` | MOD 1 Depth | -100 % to 100 % | 0 % | How far the target moves. In the middle nothing moves. |
| `mod1Target` | MOD 1 Target | TUNE 1 to NEXT DEPTH | WIDTH 1 | The control that moves. |
| `mod1Sync` | MOD 1 Sync | Free to Sync | Sync | SYNC locks the modulator to the song. |
| `mod1ToTune1` | MOD 1 to TUNE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToDecay1` | MOD 1 to DECAY 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToWidth1` | MOD 1 to WIDTH 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToSweep1` | MOD 1 to RANGE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPunch1` | MOD 1 to PUNCH 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNoise1` | MOD 1 to NOISE 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToCutoff1` | MOD 1 to CUTOFF 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPan1` | MOD 1 to PAN 1 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToTune2` | MOD 1 to TUNE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToDecay2` | MOD 1 to DECAY 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToWidth2` | MOD 1 to WIDTH 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToSweep2` | MOD 1 to RANGE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPunch2` | MOD 1 to PUNCH 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNoise2` | MOD 1 to NOISE 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToCutoff2` | MOD 1 to CUTOFF 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToPan2` | MOD 1 to PAN 2 | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNextRate` | MOD 1 to NEXT RATE | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1ToNextDepth` | MOD 1 to NEXT DEPTH | -100 % to 100 % | 0 % | An extra target from the table. |
| `mod1On` to `mod8On` | MOD 1 On to MOD 8 On | Off / On | On | Switches this modulator off and on. Its settings stay. New in 2.1, at the end of the list. |
