# Pearl Syncussion SY-1: what is documented, what is our decision

## Sources and whether they opened
| Source | Result |
| --- | --- |
| Pearl owner's manual (zoeblade.com) | Opened. A scan without text; all four pages read by eye |
| Behringer SYNCUSSION product page and quick start guide | Product page opened, guide read in excerpts |
| dsl-man wiki, SY-1M | Opened: oscillator routing per mode, calibration notes |
| remork.blogspot.com | Opened: only links to a service manual scan on Mediafire, which was not downloaded |
| maffez.com, SY-1 remake | Opened in addition: circuit discussion (VCO, VCF, envelopes, S/H) |
| alyjameslab.com, SY-4X | Opened in addition: technical overview of the original |

**The service manual and schematic were not read.** No recording of a real SY-1 was measured or compared.

## Documented and implemented
- Two identical channels. Panel order: OSC MODE, TUNE, DECAY, WIDTH, SWEEP SPEED / RANGE, LFO SPEED / DEPTH, S/H, OUTPUT; switches UP-OFF-DOWN and square-OFF-triangle; trigger lamp. Rear: tune pedal, mute pedal, two inputs with sensitivity.
- TUNE moves both oscillators *and* the filter cutoff.
- SWEEP: the pitch starts at TUNE and travels to a final pitch set by RANGE (manual). The circuit fits: a trigger empties a capacitor, and its recharge is the sweep.
- WIDTH: the filter starts high and falls as the hit fades. Two-pole low-pass with unequal stages, no resonance.
- DECAY: 6 ms to 2.5 s, depending on tuning (Behringer). TUNE influences the decay (maffez, Aly James).
- LFO 0.4 to 50 Hz (Behringer), square or triangle, moves the pitch.
- S/H samples the running LFO at each hit (maffez, Aly James). That also explains the manual: its speed is set by LFO SPEED, it works with the LFO switch off, and the tune changes with every hit.
- The oscillators run free. A hit does not reset them.

| Mode | Routing |
| --- | --- |
| A | Oscillator 1 alone, triangle |
| B | Oscillator 1 bends oscillator 2, only 2 is heard |
| C | Both mixed, oscillator 1 quieter, oscillator 2 higher |
| D | As C. The hit envelope bends the pitch, so harder hits start higher. SWEEP SPEED and RANGE are not connected |
| E | Oscillator 1 bends oscillator 2, which becomes a pseudo sawtooth |
| F | Noise only |

## Contradiction: noise in mode E
The Pearl manual and Behringer say mode E contains noise. The dsl-man wiki and Aly James say it does not. ZAPSTOCK follows the manual by default; the **MODE E** switch (Manual / Circuit) removes the noise.

## Our calibration (not documented anywhere we could read)
| Item | Value |
| --- | --- |
| TUNE range | 30 Hz to 1.92 kHz |
| RANGE / sweep time | 0 to 5 octaves / 4 s to 6 ms |
| LFO DEPTH / S/H range | up to +-2 octaves / +-1 octave |
| Interval of oscillator 2 | B 1.47, C and D 2.76, E 4.14 times TUNE |
| FM depth | B 1.3, C and D 0.1, E 1.9 octaves |
| Mode D sweep | 2.2 octaves at a full hit |
| Direction of the TUNE-to-DECAY link | higher tuning, shorter decay |
| Component tolerance | +-1.2 % slope, +-0.4 % of an octave between the oscillators, fixed per channel |

All of these sit in `Source/dsp/SyncussionModes.h` and at the top of `Source/ParamDefs.h`. With recordings of a real unit they can be corrected in minutes.
