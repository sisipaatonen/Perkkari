# Perkkari: build plan

Jan 1, 2027

## What we are building

Perkkari is a percussion player for Logic Pro that follows the song, plays simple pop parts by itself and synthesizes every sound. You pick what the song needs, such as “Lift the chorus”, and it plays a part that already leaves room for the drums and the vocal. You then shape it with one pad and three knobs: Groove, Dynamics and Humanize.

| Decision | Choice | Reason |
| --- | --- | --- |
| Format | AUv2 instrument for Apple silicon Macs, and nothing else for now | AUv2 is the direct route into Logic. JUCE can add VST3 and standalone builds later. |
| Sound | Modal resonators for drums, wood and metal, and a particle model for shakers and tambourines | Both methods are documented, light on CPU and need no recordings |
| Musical idea | Four players with one job each: Pulse, Backbeat, Hands and Colour | Parts that own separate jobs do not pile up on the same beats |
| Simplicity | Every hit in the library carries a tier from 1 to 3, and the default shows tier 1 | Busy becomes a choice the user makes, and the simple version is always a complete part |
| Window | One screen, modelled on the Session Player idea of a pad plus visible patterns | The user never has to open a second page to get a finished part |
| Effects | None. Each lane gets its own stereo output | Logic’s own reverb and compression do that work better |
| Name | Perkkari is the working title | It can change without touching plugin codes if we fix those codes early |

## Common problems and how Perkkari answers them

Six problems come up again and again in percussion plugins, and each one sets a design rule here.

| Problem | What the research says | Design rule |
| --- | --- | --- |
| Parts are too busy for pop | MusicRadar’s producers [keep percussion sparse](https://www.musicradar.com/tuition/tech/10-ways-to-create-better-percussion-parts-610268) because it supports the song, and they [keep each layer simple](https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430) because layers add up fast. In [a listening study of funk drum breaks](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3989225/), medium syncopation made people want to move the most. | The default plays tier 1 only. A checker rejects any pattern or preset above fixed density and syncopation limits. |
| Percussion fights the snare | The same producers [leave the backbeat to the snare](https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430), with tambourine or cabasa as the usual companions. | Only the Backbeat lane is built to reinforce two and four. The other lanes fill gaps. |
| Shakers sound late | Slow-attack sounds [land late when snapped to the grid](https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430). In my prototype, shaken sounds peak 8 to 40 ms after they become audible. | The engine starts each gesture early so that its peak lands on the beat. |
| Repeated hits sound mechanical | Users report that [round robin on a predictable cycle](https://www.kvraudio.com/forum/viewtopic.php?p=5360528) is hardly better than one repeated sample. | Each drum is one resonator that keeps ringing between hits, so every hit meets a different state. |
| Humanize means random timing | Listeners rated quantized and originally performed timing [equally high for groove](https://pmc.ncbi.nlm.nih.gov/articles/PMC5050221), and exaggerated timing lower. Another study found that listeners prefer [slowly drifting, correlated deviations](https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537) to uncorrelated ones. | Timing drift is small, correlated and capped. Level and tone carry most of the human feel. |
| Parts no human could play | A conga player [cannot hit more than two drums at once](https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430), and alternating hands sounds more natural. | Each player has two hands. The engine alternates them and drops impossible hits. |

### Where the current products leave room

- **Logic’s Drummer percussion** offers [a complexity and loudness pad, mute icons, variation sliders, Humanize and Phrase Variation](https://www.soundonsound.com/techniques/perc-logic-pro-1032). Sound On Sound’s 2017 walkthrough calls its simple kits plain sampler patches and sends readers to MIDI conversion for finer control. Perkkari keeps the pad, and adds named patterns and real control over the sound.
- **Klevgrand Skaka** has [12 slots with a sequencer each](https://www.soundonsound.com/reviews/klevgrand-skaka) and a believable player feel. It uses samples and covers shaken instruments only.
- **SWAM Percussion Designer**, released in late 2026, [models every hit without samples](https://audiomodeling.com/products/swam-percussion-designer). Its product page describes a sound-design instrument and mentions no sequencer or player.

I found no product that combines modelled sound, a built-in player and parts kept simple for pop. That gap is Perkkari’s reason to exist.

## Scope of version 1

Version 1 ships 29 instruments in four lanes, 52 patterns, 9 fills and at least 150 presets. One player works in each lane, and a lane can be switched off.

| Lane | Its job | Instruments |
| --- | --- | --- |
| Pulse | Keeps eighths or sixteenths moving | Egg shaker, tube shaker, maraca, cabasa, caxixi, shekere, machine shaker. Every tambourine can play here too. |
| Backbeat | Marks two and four, or every beat | Bright steel tambourine, warm brass tambourine, dry vintage tambourine, half-moon tambourine, headed tambourine, small clap, group clap, machine clap, finger snap |
| Hands | Answers the groove with pitch | Congas, machine congas, bongos, cajón, timbales |
| Colour | Adds one wooden or metal figure | Claves, machine claves, wood blocks, large cowbell, small cowbell, machine cowbell, agogô, guiro |

The machine versions are analog-style synthesis and cover the “other synthetic sounds” part of the brief. I added claps and snaps because pop percussion relies on them and the same noise model produces them cheaply.

**Left out of version 1**

- Chimes, triangle, rainstick and other one-shots
- Reverb, delay, compression and EQ
- Sample import
- Full salsa parts such as cáscara and montuno bell, because they break the simplicity rule
- Groove learning from a dropped MIDI region, AUv3 and iPad, which are good candidates for version 1.1

## UX

A user gets a finished part in three moves: choose what the song needs, press play, and nudge the pad. Everything they need sits in one window.

![Main window](docs/ui-mockup.png)

Dashed outlines show the quiet hits that appear when the user drags the pad to the right. `docs/ui-mockup.html` is the source of the drawing, and `docs/draw.sh` draws it again after a change.

### What each area does

| Area | Behaviour |
| --- | --- |
| Preset field | Opens a browser grouped by what the song needs: Keep it moving, Lift the chorus, Warm the verse, Sixties and seventies soul, Disco and dance, Acoustic, Latin touch, Six-eight and shuffle. Presets audition in time with the song. |
| New take | Gives the same part a fresh performance. The take number is saved, so any take can be recalled. |
| Scenes | Six renameable slots. Each stores the lanes, patterns and pad position. Feel stays shared so that the song keeps one groove. |
| Lane | The circle switches it on. Clicking the instrument or the pattern opens a menu that auditions on hover. Clicking a step cycles accent, normal, ghost and off, and the pattern becomes “Edited”. |
| Pad | Left to right moves through Simple, Fuller and Busy. Bottom to top moves from soft hands to hard hits, which changes tone more than level. |
| Feel, Swing | Feel sets push and pull per lane. Swing is an exact percentage that the user can match to a drum loop. |
| Knobs | Groove, Dynamics and Humanize, explained under “Groove, dynamics and humanize”. |
| Fill | Off, or every 4, 8 or 16 bars. |
| Mix | Swaps the step view for level, pan, mute, solo, tune, ring, brightness and nudge per lane. |
| Listen | Plays the part at the host tempo while the song is stopped. |
| Drag MIDI | Drags the current scene to a Logic track. A small menu selects one lane or all lanes. |

### Interaction rules

1. Opening the plugin loads “Egg and backbeat tambourine”, so pressing play makes music straight away.
2. Listen, in the bottom row, plays the part at the host tempo while the song is stopped.
3. Every control shows its value while it moves, resets on double-click and accepts typed numbers.
4. Undo covers every change, including New take.
5. Lanes never change each other silently. When the two-sixteenth-lanes rule thins a lane, its removed steps stay visible with dashed outlines and a short line explains why.
6. Keyboard focus, VoiceOver labels and 24 px minimum targets apply to every control.

### Look

Perkkari belongs to the same family as VOICER and Raiseri and shares their hardware look: a grey metal body, square keys that travel when pressed, a dark display and round white knobs. The window opens at 980 × 680 and scales from 75% to 200%. Like the other two, it has one look and does not follow the system’s light or dark setting.

| Token | Colour | Used for |
| --- | --- | --- |
| Body | #D3D7D9 | Window background |
| Body line | #B4BABD | Edges, and darkened for the side of a key |
| Key | #F1F3F3 | Keys and knobs |
| Ink | #1B1F21 | Text on the body and keys, and the key of the current scene |
| Soft ink | #4A5154 | Names of knobs and settings |
| Screen | #15191B | The lanes and the pad |
| Screen low | #2C3336 | Empty steps and lines on the display |
| Glow | #E9EDED | Hits, and main text on the display |
| Soft glow | #98A2A6 | Dashed hits, the ruler, and brightened for quiet text on the display |
| Accent, the only one | #E4632F | New take and the playhead |

I checked every text pair, and the lowest contrast ratio is 4.84 to 1, which passes WCAG AA. Use Geist for words and Geist Mono for values and the headline on the display; both ship inside the plugin. Icons come from Phosphor. Use one corner radius of 9 px, sentence case and plain words. Leave out photographs of drums, wood textures and glowing knobs. The only moving parts are the playhead, the hit flash on a step and the lane meters, and the flash respects Reduce Motion.

The colours, fonts and drawing code in `src/ui/Look` started as a copy of Raiseri’s `src/Look`. Take keys, knobs and display buttons from there too, so that the three plugins stay alike.

## Groove engine

The engine turns a bar number, the current scene and a take number into a list of strokes. It keeps no hidden state, so the same bar always plays the same way in playback, in a bounce and after a jump.

### Tiers keep every level musical

A person decides in advance which hits belong to the simple part and which ones decorate it. Each step in the library therefore carries a tier.

| Pad position | Plays | Character |
| --- | --- | --- |
| Simple, 0 to 33% | Tier 1 | The part you would hum |
| Fuller, 34 to 66% | Tiers 1 and 2 | Adds the off-hand or the in-between sixteenths |
| Busy, 67 to 100% | Tiers 1 to 3 | Adds ghost notes and hand movement |

Hits from a new tier enter 6 dB quiet and reach full level 10 points further along, so dragging the pad never causes a jump.

### Rules that keep the lanes apart

1. At any pad position, only one lane may play continuous sixteenths. If two lanes ask for them, the lower lane in the window falls back to its tier 1 hits.
2. Each player has two hands. Two open conga tones may sound together only on different drums, and a hand needs at least 70 ms between strokes.
3. Strokes alternate hands by default. Shaken instruments alternate forward and back, and the back stroke is softer and brighter.
4. Lanes combine only when their grids agree. A 16-step pattern may join a 12-step groove when all its hits fall on quarter notes.
5. A scene change takes effect on the next sixteenth step. Ringing strokes finish naturally.

### Phrases and fills

A four-bar phrase plays the pattern three times as written. In the fourth bar the engine may change one hit: it drops a tier 2 hit, adds one, or moves an accent. The take number decides which.

Fills replace only the last beat of the phrase. The player picks one fill from the library that suits its lane, and only one lane fills at a time. The “breath” fill is silence, and the engine chooses it about a third of the time because a gap before the downbeat works well in pop.

### Time signatures and playback modes

Version 1 supports 4/4, 6/8 and 12/8. In other signatures the engine cuts or repeats the pattern at the bar line.

- **Follow song** plays whenever Logic plays. This is the default.
- **Follow MIDI keys** plays a scene while its key is held, from C0 for Verse to F0 for Outro in Logic’s note naming. The user can then arrange scenes as MIDI regions, much like Session Player regions.
- In both modes, notes in the General MIDI percussion range trigger single sounds.

## Pattern library

The library below is complete for the first build: 52 patterns and 9 fills. Save the block as `content/patterns.txt` exactly as written. I ran all of it through a checker for length, legal strokes, matching rests, density and syncopation, and every line passes.

Each line holds three strings of equal length. The first gives the stroke, the second its level from 1 to 9, and the third its tier. A dot is a rest. Grid 16 divides the bar into sixteenths, and grid 12 divides it into triplets or 12/8 eighths.

```
# id                   grid bars strokes / level / tier
pulse.quarters       16 1  F...F...F...F...  8...6...7...6...  1...1...1...1...
pulse.eighths        16 1  F.b.F.b.F.b.F.b.  8.4.7.4.8.4.7.4.  1.1.1.1.1.1.1.1.
pulse.offbeats       16 1  b.F.b.F.b.F.b.F.  3.8.3.7.3.8.3.7.  2.1.2.1.2.1.2.1.
pulse.sixteenths     16 1  FbFbFbFbFbFbFbFb  8253725382537253  1212121212121212
pulse.backbeat16     16 1  FbFbFbFbFbFbFbFb  4232823242328232  1212121212121212
pulse.offbeat16      16 1  FbFbFbFbFbFbFbFb  4282427342824273  1212121212121212
pulse.gallop         16 1  F.FbF.FbF.FbF.Fb  8.357.358.357.35  1.121.121.121.12
pulse.pickup         16 1  F.b.F.b.F.b.F.bF  8.4.7.4.8.4.7.46  1.1.1.1.1.1.1.12
pulse.breath         16 1  F.b.F.b.F.b.....  8.4.7.4.8.4.....  1.1.1.1.1.1.....
pulse.shuffle        12 1  F.bF.bF.bF.b      8.47.48.47.4      1.11.11.11.1
pulse.sixeight       12 1  FbbFbbFbbFbb      833633733633      111111111111
back.twofour         16 1  ....X.......X...  ....8.......8...  ....1.......1...
back.four            16 1  ............X...  ............8...  ............1...
back.three           16 1  ........X.......  ........8.......  ........1.......
back.allfour         16 1  X...X...X...X...  6...8...6...8...  1...1...1...1...
back.pickup          16 1  ....X.......X.X.  ....8.......8.6.  ....1.......1.2.
back.push            16 1  ....X.....X.X...  ....8.....5.8...  ....1.....2.1...
back.twobar          16 2  ....X.......X.......X.......X.X.  ....8.......8.......8.......8.7.  ....1.......1.......1.......1.1.
back.soul8           16 1  F.b.H.b.F.b.H.b.  5.3.9.3.5.3.9.3.  1.2.1.2.1.2.1.2.
back.soul16          16 1  FbFbHbFbFbFbHbFb  4232923242329232  1323132313231323
back.sixeight        12 1  ...X.....X..      ...8.....8..      ...1.....1..
hands.fourand        16 1  h.t.....h.t.O.O.  3.2.....3.2.8.8.  2.3.....2.3.1.1.
hands.tumbao         16 1  h.t.S.t.h.t.O.O.  3.2.7.2.3.2.8.8.  2.3.1.3.2.3.1.1.
hands.tumbao2        16 2  h.t.S.t.h.t.O.O.h.t.S.L.L.t.O.O.  3.2.7.2.3.2.8.8.3.2.7.8.7.2.8.8.  2.3.1.3.2.3.1.1.2.3.1.1.2.3.1.1.
hands.tumbao16       16 1  htSthtOOhtSthtOO  3272328832723288  3323331133233311
hands.tresillo       16 1  O..t..L..t..O.t.  8..2..7..2..7.2.  1..3..1..3..1.3.
hands.answer         16 1  t...t.O.O...t.L.  2...2.8.6...2.7.  3...3.1.2...3.1.
hands.lowanchor      16 1  L...t...L...O.O.  7...2...6...8.8.  1...3...2...1.1.
hands.lift           16 1  O.O...L.O.O...L.  5.7...8.5.7...8.  2.1...1.2.1...1.
hands.martillo       16 1  H.f.t.f.H.f.L.f.  8.3.4.3.7.3.7.3.  1.3.2.3.1.3.1.3.
hands.bongo16        16 1  HftfHftfHftfLftf  7242624272428242  1323132313231323
hands.bongopickup    16 1  ............H.HL  ............6.78  ............2.11
hands.cajonfloor     16 1  B.g.S.g.B.g.S.g.  8.3.8.3.7.3.8.3.  1.2.1.2.1.2.1.2.
hands.cajonpop       16 1  B.g.S.gB.gB.S.g.  8.2.8.26.27.8.2.  1.3.1.32.31.1.3.
hands.shell8         16 1  K.K.K.K.K.K.K.K.  7.4.6.4.7.4.6.4.  1.2.1.2.1.2.1.2.
hands.rimfour        16 1  ............R...  ............8...  ............1...
hands.lowhigh        16 1  ......L.......H.  ......7.......7.  ......1.......1.
hands.sixeight       12 1  L.tS.tL.tS.O      8.26.27.26.7      1.31.31.31.2
colour.sonclave      16 2  X.....X.....X.......X...X.......  8.....7.....8.......7...8.......  1.....1.....1.......1...1.......
colour.sonclave16    16 1  X..X..X...X.X...  8..7..8...7.8...  1..1..1...1.1...
colour.bossaclave    16 1  X..X..X...X..X..  8..7..8...7..7..  1..1..1...1..1..
colour.tresillo      16 1  X.....X.....X...  8.....7.....7...  1.....1.....1...
colour.tresillo16    16 1  X..X..X.X..X..X.  8..6..7.7..6..7.  1..1..1.1..1..1.
colour.bellquarters  16 1  X.x.X.x.X.x.X.x.  8.3.6.3.7.3.6.3.  1.3.1.3.1.3.1.3.
colour.belloff       16 1  ..X...X...X...X.  ..7...7...7...7.  ..1...1...1...1.
colour.bellone       16 1  X...............  8...............  1...............
colour.clipclop      16 1  H.L.H.L.H.L.H.L.  7.5.6.5.7.5.6.5.  1.1.2.2.1.1.2.2.
colour.blockpickup   16 1  ..........H.L...  ..........7.6...  ..........1.1...
colour.guirochacha   16 1  G...g.g.G...g.g.  7...5.5.7...5.5.  1...2.2.1...2.2.
colour.guirotwofour  16 1  ....g.......g...  ....7.......7...  ....1.......1...
colour.agogo         16 1  H..H..L.........  7..6..7.........  1..1..1.........
colour.bellsixeight  12 1  X..X..X..X..      8..6..7..6..      1..1..1..1..
fill.breath          4  1  ....              ....              ....
fill.swell           4  1  FbFb              3579              1111
fill.swell12         3  1  Fbb               579               111
fill.tambroll        4  1  RRRR              4579              1111
fill.clapdouble      4  1  X.X.              8.7.              1.1.
fill.congapick       4  1  O.OO              6.88              1.11
fill.bongodown       4  1  HHLL              6678              1111
fill.timbale         4  1  H.HL              7.78              1.11
fill.blockpair       4  1  ..HL              ..76              ..11
```

### Stroke letters

| Lane | Letters |
| --- | --- |
| Pulse, shaken tambourine | F forward, b back, H hit on the palm, R roll |
| Backbeat | X hit, x light hit |
| Congas | O open tone on the high drum, L open tone on the low drum, S slap, B bass, M muffled, h heel, t toe |
| Bongos | H high drum, L low drum, f finger, t thumb |
| Cajón | B bass, S slap, g ghost tap |
| Timbales | H high head, L low head, K shell, R rimshot |
| Colour | X hit, x light hit, H high, L low, G long scrape, g short scrape |

### Checker rules for every future pattern

The build fails when a pattern breaks one of these rules.

1. All three strings have the same length, equal to grid times bars, and their rests line up.
2. Every stroke letter is legal for its lane.
3. Tier 1 holds at most 8 hits per bar, except in the 12-step Pulse patterns.
4. Syncopation is 7 or lower at tier 1 and 9 or lower at tier 3. An accent is any hit with level 5 or higher. For each accent, find the heaviest empty step before the next accent; if it outweighs the accent’s own step, add the difference. Divide the sum by the number of bars. The 16-step weights are 0 -4 -3 -4 -2 -4 -3 -4 -1 -4 -3 -4 -2 -4 -3 -4, and the 12-step weights are 0 -3 -3 -2 -3 -3 -1 -3 -3 -2 -3 -3. Steady off-beats score 7.
5. In a preset, tier 1 adds up to at most 20 hits per bar over all lanes. The launch presets reach 16.

## Groove, dynamics and humanize

The three knobs do three separate jobs. Groove moves hits on purpose, Dynamics sets the contrast between quiet and loud, and Humanize adds small imperfections.

### How a hit gets its time

```
time = grid + swing + feelOffset * Groove + drift * Humanize + laneNudge

swingShift  = (2S - 1) * step                 // odd sixteenths only, S = 0.50 to 0.66
S_used      = max(0.50, min(S, 1 - 90 / (2 * stepMs)))   // the short note stays near 90 ms or longer
drift_ms    = 5.0 * d(k) + 2.0 * w(k)
limit       = min(15 ms, 0.12 * stepMs)
```

- **Swing** stays exact because the user may need to match a drum loop. The 90 ms floor follows [measurements of jazz drummers](https://mcg.uva.nl/mcg-2023/papers/honing-haas-2008.pdf), whose short swung note stays close to 100 ms as the tempo rises. At 120 BPM the floor allows 64% swing, and at 140 BPM it allows 58%.
- **Feel offsets** are small and differ per lane, as the table shows. Groove scales them from 0 to 100%, with a default of 75%.
- **Drift** `d(k)` is pink noise: the average of six hashed random values, where value j changes every 2^j steps, divided so that its standard deviation is 1. All lanes share 60% of its power and own the remaining 40%, so the players lean together. `w(k)` is independent noise. I simulated this formula and measured a spectral slope of -1.02, which is the pink noise target.
- **Humanize** defaults to 35%, which gives a timing spread of about 1.9 ms. At 100% the spread is about 5.3 ms at 120 BPM.

| Feel, offset in ms at 100% Groove | Pulse | Backbeat | Hands | Colour |
| --- | --- | --- | --- | --- |
| Straight | 0 | 0 | 0 | 0 |
| Laid back | +4 | +10 | +8 | +6 |
| Pushed | -6 | -2 | -5 | -4 |

These offsets are starting values. Phase 3 tunes them by ear against real songs.

### How a hit gets its force

```
F      = (level / 9) ^ (0.3 + 1.4 * Dynamics)     // Dynamics defaults to 0.5
force  = F * padForce * humanForce
gain   = 20 * log10(F) dB
```

At the default, a level 2 ghost note sits 13 dB below a level 9 accent. The gap shrinks to 4 dB at 0% and grows to 22 dB at 100%.

Force also changes the tone, because a harder hit on a real drum is brighter and shorter in contact. Contact time scales with force to the power of -0.3. The vertical pad axis drives force from 0.35 to 1.0, and the engine makes up half of the lost level, so soft playing sounds soft and stays audible.

Humanize also moves the strike position by up to 6% of the drum radius, contact time by up to 10%, and level by about 1.5 dB at 100%. These values use their own pink noise streams.

## Sound engine

Five building blocks cover all 29 instruments. Each instrument is one object that stays alive for the whole song, so a new hit lands on a drum that may still be ringing.

![Signal flow](docs/signal-flow.png)

Logic transport · Tempo, bar and position\
Scene and controls · Patterns, pad, feel, take\
MIDI notes · Single sounds by hand\
Groove engine · Turns a bar number, a scene and a take into strokes. · Also writes the file for Drag MIDI.\
Stroke scheduler · Starts each stroke early so that its peak lands on the beat, and gives it to a hand.\
Pulse · Beads in a shell, · jingles in a ring\
Backbeat · Struck jingles, · claps and snaps\
Hands · Drum skins, air · and shells\
Colour · Wood bars, bells, · scraped ridges\
Lane mix · Level, pan, mute and solo for each lane\
Main stereo output\
Four stereo lane outputs

### 1. Resonator bank, used by everything that rings

```
r  = exp(-6.91 / (T60 * sampleRate))
x' = r*cos(w)*x - r*sin(w)*y + gain * excitation
y' = r*sin(w)*x + r*cos(w)*y
```

This coupled form accepts changes of pitch and decay while it rings, which hand damping and pitch glide need. Store modes as arrays so that the compiler can vectorise the loop. My test ran 400 modes at 48 kHz on 0.27% of one 2.3 GHz server core.

### 2. Drum skin

An ideal round skin has modes at 1.000, 1.593, 2.136, 2.295, 2.653, 2.917, 3.155, 3.500, 3.598, 3.652, 4.060 and 4.230 times its lowest pitch. The strike position decides how loud each one is:

```
gain(m,n) = |J_m(j_mn * rho) / J_m+1(j_mn)| / sqrt(ratio)     // rho: 0 = centre, 1 = rim
1/T60(f)  = s0 + s1 * f^2                                     // high modes die faster
```

Compute the Bessel values once into a table with 64 positions. A bass stroke lands near the centre and adds one low air resonance from the drum body. An open tone lands near the rim. A slap damps the lowest mode with the hand and adds a short noise burst. Published spectra of a conga, as [discussed by players](https://mycongaplace.com/forum/eng/viewtopic.php?p=67165), put the open tone near 240 Hz and the bass near 70 Hz, which fits the recipe values below.

### 3. Hand contact

The excitation is a raised-cosine pulse whose length is the contact time. A soft finger touches for about 2 ms and a slap for about 0.35 ms, so a shorter pulse sounds brighter. After a muted stroke the hand stays on the skin: multiply the loss of all modes for the length of the contact, then release it.

### 4. Particles, for shakers and tambourines

Use Perry Cook’s [PhISEM method](https://ccrma.stanford.edu/software/stk/classstk_1_1Shakers.html), which the Synthesis ToolKit publishes under a permissive licence. Beads collide at random moments, each collision adds a tiny burst of noise, and the shell filters the result.

- Collisions per second = beads × sample rate / 1024 at 44.1 kHz, so 25 beads give about 1,080. Keep this rate constant at other sample rates.
- Each burst decays in 3 to 4 ms.
- A stroke supplies an energy curve: it rises while the hand swings, peaks when the beads slam into the wall, and decays.
- A tambourine gives every jingle pair its own small resonator bank, detuned by up to 6% and panned slightly apart. Each collision picks one pair. This removes the static hiss of a single noise source.

### 5. Scrapes, claps and machines

- **Guiro:** the stick crosses ridges at a rising rate. Each ridge sends one 0.25 ms pulse into two body resonances.
- **Claps and snaps:** several short noise bursts start within a few milliseconds of each other, one per hand.
- **Machine sounds:** classic analog drum machine methods built from sines, squares and filtered noise.

### Rules for the audio code

1. The audio thread never allocates, locks, logs or reads files.
2. All randomness comes from a hash of take, lane, bar, step and stroke. Two bounces from the same bar are identical.
3. Flush denormals, and skip any model whose output stayed below -100 dBFS for 200 ms.
4. Run at 44.1, 48, 88.2, 96 and 192 kHz. Drop modes above 45% of the sample rate.
5. Calibrate every instrument so that a level 9 hit at 0 dB peaks at -12 dBFS and sounds equally loud to its neighbours. Presets peak between -10 and -6 dBFS.

## Instrument recipes

I synthesized most of these recipes in a quick prototype and measured them. The last columns show what the prototype produced, so Claude Code can check its own version against numbers. I could not listen to the results, and your ears decide the final values in Phases 1 and 4.

Decay means the time to fall by 60 dB. Centroid is the balance point of the spectrum, a fair measure of brightness.

### Drum strokes

| Stroke | Lowest pitch, Hz | Strike position | Contact, ms | Decay low / high modes, s | Extra | Measured decay, ms | Measured centroid, Hz |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Conga open, high drum | 262 | 0.78 | 1.4 | 0.42 / 0.13 | Noise 8% | 362 | 450 |
| Conga open, low drum | 196 | 0.78 | 1.6 | 0.50 / 0.15 | Noise 8% | 423 | 370 |
| Conga slap | 262 | 0.92 | 0.35 | 0.10 / 0.11 | Lowest mode at 25%, noise 55% at 1.5 to 6.5 kHz for 22 ms | 114 | 1,490 |
| Conga bass | 262 | 0.05 | 4.0 | 0.10 / 0.05 | Air resonance at 78 Hz, decay 0.28 s | 284 | 70 |
| Conga muffled | 262 | 0.72 | 1.8 | 0.10 / 0.04 | Noise 10% | 93 | 320 |
| Conga heel and toe | 262 | 0.50 | 2.2 | 0.05 / 0.03 | Noise 35% at 0.6 to 3 kHz | 56 | 340 |
| Bongo high | 430 | 0.80 | 0.8 | 0.24 / 0.08 | Noise 12% | 208 | 810 |
| Bongo low | 315 | 0.80 | 1.0 | 0.30 / 0.10 | Noise 10% | 254 | 620 |
| Bongo finger and thumb | 430 | 0.90 | 0.7 | 0.07 / 0.04 | Noise 30% | 61 | 1,130 |
| Timbale high head | 300 | 0.80 | 0.5 | 0.55 / 0.18 | Shell modes at 25%. The second mode, 478 Hz, carries the pitch. | 428 | 750 |
| Timbale rimshot | 300 | 0.95 | 0.3 | 0.40 / 0.16 | Shell modes at 90%, decay 0.22 s | 249 | 1,590 |

The low timbale uses 225 Hz. Timbale shell modes sit at 1180, 1730, 2640, 3470, 4420 and 5900 Hz with decays from 0.10 down to 0.05 s.

The cajón bass excites an air resonance at 86 Hz for 0.26 s with a 3.5 ms contact. Its slap excites plate modes at 185, 272, 408, 560, 735, 990, 1310 and 1750 Hz for 0.04 to 0.09 s, with a 70 ms snare-wire noise from 2.5 to 9 kHz at 45%.

### Wood and metal

| Sound | Modes, Hz | Decay per mode, s | Contact, ms | Measured decay, ms |
| --- | --- | --- | --- | --- |
| Claves | 2450, 6750 | 0.085, 0.03 | 0.18 | 85 |
| Wood block high | 980, 1690, 2710 | 0.075, 0.05, 0.03 | 0.35 | 74 |
| Wood block low | 720, 1260, 2050 | 0.09, 0.06, 0.035 | 0.45 | 90 |
| Large cowbell, open | 562, 845, 1262, 1835, 2480, 3390, 4620 | 0.38, 0.42, 0.24, 0.18, 0.14, 0.10, 0.08 | 0.3 | 403 |
| Large cowbell, muted | The same modes | 0.10 down to 0.04 | 0.35 | 105 |
| Agogô high | 1090, 1740, 2890, 4180 | 0.36, 0.30, 0.18, 0.12 | 0.25 | 354 |
| Agogô low | 815, 1310, 2180, 3150 | 0.40, 0.33, 0.20, 0.14 | 0.3 | 392 |

The small cowbell multiplies the large cowbell’s modes by 1.35.

### Shakers

| Sound | Beads | Shell resonances, Hz (pole radius) | Swing, ms | Tail, ms | Measured peak after the sound becomes audible, ms | Measured centroid, Hz |
| --- | --- | --- | --- | --- | --- | --- |
| Egg | 60 | 6800 (0.72), 9800 (0.78) | 45 | 90 | 23 | 8,770 |
| Tube | 45 | 4900 (0.80), 8300 (0.72) | 50 | 110 | 28 | 7,510 |
| Maraca | 25 | 3200 (0.96) | 35 | 80 | 8 | 3,360 |
| Cabasa | 300 | 3000 (0.70), 7200 (0.60) | 30 | 60 | 17 | 7,560 |
| Caxixi | 40 | 4100 (0.90), 6900 (0.80) | 40 | 100 | 28 | 6,430 |
| Shekere | 64 | 5500 (0.60), 620 (0.97) | 45 | 130 | 40 | 7,870 |

Pole radii apply at 44.1 kHz. Back strokes use a 20% longer swing, a 20% shorter tail and 2 dB more above 6 kHz. Swing time also shrinks with tempo: cap it at 45% of the time between strokes.

### Tambourines

| Sound | Jingle modes, Hz | Mode decays, s | Jingle pairs | Tail, ms | Measured decay, ms | Measured centroid, Hz |
| --- | --- | --- | --- | --- | --- | --- |
| Bright steel | 5600, 8100, 10400, 13200 | 0.12, 0.10, 0.07, 0.05 | 16 | 220 | 210 | 8,060 |
| Warm brass | 3900, 5700, 7600, 9900 | 0.16, 0.13, 0.09, 0.06 | 12 | 260 | 294 | 5,670 |
| Dry vintage | 3100, 4700, 6900 | 0.05, 0.045, 0.03 | 10 | 140 | 133 | 4,380 |
| Half-moon | 6400, 9100, 11800 | 0.08, 0.06, 0.04 | 8 | 150 | 156 | 8,890 |
| Headed | Warm brass, plus a 420 Hz skin with 0.12 s decay | As warm brass | 10 | 200 | Not measured | Not measured |

A palm hit adds a dull 180 Hz thump of 30 ms at 15% and shortens the swing to 5 ms. A roll is a chain of strokes at 24 per second with rising force.

### Scrape, claps and machines

| Sound | Recipe |
| --- | --- |
| Guiro | Resonances at 2500 and 4000 Hz, pole radius 0.97. Long scrape: 300 ms, ridge rate rising from 70 to 150 per second. Short scrape: 90 ms, rising from 130 to 190. |
| Small clap | 2 hands within 8 ms, noise from 0.9 to 3.2 kHz, 45 ms tail |
| Group clap | 8 hands within 26 ms, noise from 0.8 to 3.6 kHz, 60 ms tail, each hand slightly different |
| Finger snap | 1 burst from 1.9 to 4.2 kHz with a 38 ms tail, plus one 2350 Hz mode for 30 ms |
| Machine shaker | White noise above 5 kHz, 12 ms attack, 60 ms decay |
| Machine conga | Sine from 250 Hz (low) or 370 Hz (high), falling 12% in 20 ms, decay 0.18 s |
| Machine clap | 3 noise bursts 10 ms apart around 1 kHz, then a 120 ms tail |
| Machine claves | 2500 Hz sine, decay 0.04 s |
| Machine cowbell | Two square waves at 540 and 800 Hz through a band-pass at 2.6 kHz, decay 0.25 s |

The machine recipes come from general knowledge of analog drum machines and were not prototyped.

### User controls per instrument

Each instrument exposes only Tune (±7 semitones), Ring (50 to 200% of decay) and Brightness. Brightness moves contact time for struck sounds and shell resonance for shaken ones.

## Presets

Version 1 ships 150 presets plus 12 song sets. The first 60 are ready below; save them as `content/presets.csv`. Together they use every pattern and every instrument, and they all pass the checker.

Each lane cell names an instrument and a pattern. An empty cell means the lane is off. Busy and force give the pad position in percent.

```csv
group,name,pulse,back,hands,colour,feel,swing,busy,force
Keep it moving,Egg eighths,shaker.egg/pulse.eighths,,,,straight,50,20,50
Keep it moving,Soft egg sixteenths,shaker.egg/pulse.sixteenths,,,,straight,54,50,35
Keep it moving,Tube shaker leaning on two and four,shaker.tube/pulse.backbeat16,,,,laidback,54,50,55
Keep it moving,Cabasa off-beats,shaker.cabasa/pulse.offbeat16,,,,straight,50,50,50
Keep it moving,Maraca eighths with pickup,shaker.maraca/pulse.pickup,,,,straight,50,45,50
Keep it moving,Caxixi gallop,shaker.caxixi/pulse.gallop,,,,straight,52,50,50
Keep it moving,Room before the one,shaker.egg/pulse.breath,,,,laidback,50,20,45
Keep it moving,Half-moon quarters,tamb.half/pulse.quarters,,,,straight,50,20,50
Keep it moving,Agogo answer,shaker.egg/pulse.eighths,,,agogo.pair/colour.agogo,straight,50,25,50
Lift the chorus,Tambourine on two and four,,tamb.bright/back.twofour,,,straight,50,20,70
Lift the chorus,Chorus tambourine in eighths,,tamb.bright/back.soul8,,,straight,50,50,70
Lift the chorus,Chorus tambourine in sixteenths,,tamb.brass/back.soul16,,,straight,54,80,70
Lift the chorus,Egg and backbeat tambourine,shaker.egg/pulse.eighths,tamb.bright/back.twofour,,,straight,50,25,60
Lift the chorus,Full pop chorus,shaker.tube/pulse.sixteenths,tamb.bright/back.twofour,conga.pair/hands.lift,,straight,52,40,75
Lift the chorus,Claps and egg,shaker.egg/pulse.sixteenths,clap.group/back.twofour,,,straight,52,45,65
Lift the chorus,Four to the bar,shaker.tube/pulse.offbeats,tamb.brass/back.allfour,,,push,50,25,75
Lift the chorus,Claps with an answer,shaker.tube/pulse.eighths,clap.small/back.pickup,,,straight,50,40,65
Lift the chorus,Headed tambourine push,shaker.egg/pulse.eighths,tamb.headed/back.push,,,straight,50,40,70
Warm the verse,Two open congas,,,conga.pair/hands.fourand,,laidback,50,20,45
Warm the verse,Verse congas and egg,shaker.egg/pulse.eighths,,conga.pair/hands.tumbao,,laidback,52,45,45
Warm the verse,Low conga anchor,,,conga.pair/hands.lowanchor,,laidback,50,30,45
Warm the verse,Bongo bed,shaker.maraca/pulse.eighths,,bongo.pair/hands.martillo,,straight,52,45,40
Warm the verse,Snaps and cabasa,shaker.cabasa/pulse.quarters,snap.finger/back.twofour,,,laidback,50,20,45
Warm the verse,Congas answering the kick,shaker.egg/pulse.eighths,,conga.pair/hands.answer,,straight,52,25,50
Warm the verse,Half-time verse,shaker.tube/pulse.eighths,tamb.dry/back.three,,,laidback,54,25,50
Warm the verse,Rim and shekere,shaker.shekere/pulse.quarters,,timbale.pair/hands.rimfour,,laidback,50,20,45
Warm the verse,Bongo pickup,shaker.egg/pulse.offbeats,,bongo.pair/hands.bongopickup,,laidback,50,25,40
Warm the verse,Wood blocks into four,shaker.cabasa/pulse.quarters,,,block.pair/colour.blockpickup,straight,50,20,45
Sixties and seventies soul,Soul tambourine,,tamb.dry/back.soul8,,,laidback,52,50,65
Sixties and seventies soul,Soul stomp,tamb.dry/pulse.quarters,clap.group/back.twofour,,,push,50,25,75
Sixties and seventies soul,Fast soul,,tamb.bright/back.allfour,conga.pair/hands.fourand,,push,50,25,70
Sixties and seventies soul,Congas and cabasa,shaker.cabasa/pulse.offbeat16,,conga.pair/hands.tumbao,,laidback,54,40,55
Sixties and seventies soul,Bongo sixteenths,,tamb.dry/back.four,bongo.pair/hands.bongo16,,laidback,54,80,50
Sixties and seventies soul,Soul ballad,shaker.egg/pulse.offbeats,tamb.dry/back.twobar,conga.pair/hands.tresillo,,laidback,54,25,40
Disco and dance,Disco congas,shaker.tube/pulse.offbeats,tamb.bright/back.twofour,conga.pair/hands.tumbao16,,straight,52,40,65
Disco and dance,Off-beat bell,tamb.brass/pulse.sixteenths,,,bell.small/colour.belloff,straight,50,45,65
Disco and dance,Machine shaker and clap,shaker.machine/pulse.offbeat16,clap.machine/back.twofour,,,straight,54,50,65
Disco and dance,Machine congas,shaker.machine/pulse.eighths,,conga.machine/hands.lift,,straight,54,25,60
Disco and dance,Machine clave,,clap.machine/back.twofour,,claves.machine/colour.tresillo16,straight,50,25,60
Disco and dance,Dance lift,shaker.tube/pulse.offbeats,tamb.bright/back.allfour,timbale.pair/hands.lowhigh,,push,50,25,75
Disco and dance,Timbale shells,,tamb.bright/back.twofour,timbale.pair/hands.shell8,,straight,50,45,60
Disco and dance,Machine bell on the one,shaker.machine/pulse.sixteenths,,,bell.machine/colour.bellone,straight,50,45,60
Acoustic,Cajon pop,shaker.egg/pulse.eighths,,cajon.box/hands.cajonpop,,laidback,52,40,55
Acoustic,Cajon only,,,cajon.box/hands.cajonfloor,,laidback,50,30,50
Acoustic,Cajon and half-moon,,tamb.half/back.four,cajon.box/hands.cajonfloor,,laidback,50,45,50
Acoustic,Egg and snaps,shaker.egg/pulse.eighths,snap.finger/back.twofour,,,laidback,52,20,40
Acoustic,Acoustic shuffle,shaker.egg/pulse.shuffle,snap.finger/back.twofour,,,laidback,50,25,45
Acoustic,Clip-clop blocks,,tamb.half/back.four,,block.pair/colour.clipclop,straight,52,25,45
Latin touch,Light two-conga tumbao,shaker.maraca/pulse.eighths,,conga.pair/hands.tumbao2,,straight,50,45,50
Latin touch,Son clave pop,shaker.maraca/pulse.eighths,,,claves.wood/colour.sonclave,straight,50,20,50
Latin touch,Clave in sixteenths,shaker.maraca/pulse.sixteenths,,,claves.wood/colour.sonclave16,push,50,45,65
Latin touch,Bossa clave and caxixi,shaker.caxixi/pulse.offbeat16,,,claves.wood/colour.bossaclave,laidback,50,45,40
Latin touch,Cha-cha pop,,,conga.pair/hands.tumbao,guiro.gourd/colour.guirochacha,straight,50,45,50
Latin touch,Bongo and bell,,,bongo.pair/hands.martillo,bell.large/colour.bellquarters,straight,50,45,55
Latin touch,Slow tresillo claves,shaker.egg/pulse.eighths,,,claves.wood/colour.tresillo,straight,50,20,45
Latin touch,Guiro on two and four,shaker.maraca/pulse.eighths,,,guiro.gourd/colour.guirotwofour,straight,50,20,50
Six-eight and shuffle,Six-eight ballad,shaker.egg/pulse.sixeight,tamb.brass/back.sixeight,,,laidback,50,25,45
Six-eight and shuffle,Six-eight congas,shaker.egg/pulse.sixeight,,conga.pair/hands.sixeight,,laidback,50,30,45
Six-eight and shuffle,Shuffle tambourine,tamb.dry/pulse.shuffle,clap.small/back.twofour,,,straight,50,25,65
Six-eight and shuffle,Six-eight bell,shaker.shekere/pulse.sixeight,,,bell.large/colour.bellsixeight,straight,50,25,55
```

### Growing from 60 to 150

Phase 7 adds 90 presets. Each new one starts from a launch preset and changes one thing: the instrument, the feel, the tuning or one pattern. It enters the plugin only after it passes the checker and you rate it 4 or 5 out of 5.

| Group | Launch | Version 1 |
| --- | --- | --- |
| Keep it moving | 9 | 24 |
| Lift the chorus | 9 | 28 |
| Warm the verse | 10 | 24 |
| Sixties and seventies soul | 6 | 18 |
| Disco and dance | 8 | 18 |
| Acoustic | 6 | 14 |
| Latin touch | 8 | 14 |
| Six-eight and shuffle | 4 | 10 |

### Song sets

A normal preset loads into the current scene. A song set fills all six scenes at once, and it follows one arrangement rule: Verse has one lane, Pre has two, Chorus has three, Bridge swaps an instrument, Break keeps only the pulse, and Outro repeats the Verse.

## Technical architecture

The groove engine and the sound models are plain C++20 libraries that know nothing about JUCE or Logic. The plugin is a thin shell around them. Claude Code can therefore test and render everything from the command line, without opening Logic.

| Part | Choice |
| --- | --- |
| Framework | JUCE 9.0.7, pinned as a git submodule. It was the newest release tag on 1 January 2027. |
| Build | CMake 3.22 or later, Xcode, Apple silicon only |
| Formats | AU |
| Minimum system | macOS 13 |
| Interface | Native JUCE components. A web view adds weight without helping a window this simple. |
| Tests | Catch2 for C++, Python with NumPy for measurements |
| Plugin checks | `auval` and `pluginval` at strictness 10 |

JUCE is free under the AGPLv3 for open-source work. For closed-source work, its [Starter licence](https://juce.com/get-juce/) is free up to $20,000 in revenue, and the Indie licence costs $800 once or $40 a month.

### Repository

```
perkkari/
  CLAUDE.md  PLAN.md  CMakeLists.txt
  libs/JUCE
  content/   patterns.txt  presets.csv  recipes.json
  src/engine/   patterns, groove engine, feel, scheduler    (no JUCE)
  src/dsp/      resonators, skin, particles, scrape, bursts (no JUCE)
  src/plugin/   processor, parameters, state, MIDI map
  src/ui/
  tools/render/    command-line renderer: preset or stroke to WAV
  tools/measure/   pitch, decay, centroid, peak time, loudness
  tools/lint/      pattern and preset checker
  tests/
  listening/       generated rating pages
  references/      your own recordings, ignored by git, never shipped
```

### Plugin settings

- Type `aumu`, subtype `Prkk`, manufacturer `Perk`. Never change these after the first saved Logic project.
- One stereo main output plus four optional stereo lane outputs, so Logic offers a multi-output version.
- MIDI input on, MIDI output off. [Developers report that Logic does not route MIDI from an AU instrument](https://forum.juce.com/t/au-plugin-sending-both-audio-and-midi/57765), which is why Drag MIDI exists.
- For Drag MIDI, write one temporary file and overwrite it in place. [Deleting the file first broke drops into Logic](https://forum.juce.com/t/sequoia-cannot-drop-midi-onto-logic/63841) for one developer on macOS Sequoia.
- Reported latency is zero, because the scheduler reads ahead in song position.

### Scheduler

For each audio block, ask the groove engine for all strokes whose start time falls inside the block. Search the grid from one step before the block to 100 ms after it, because swing, feel and the early shaker movement shift the start away from the grid.

When playback starts or jumps, a shaker stroke may already be late. Start it at once with a shortened swing, so that its peak still lands on the beat. Single sounds played by hand use the shortened swing too, and peak within 5 ms.

### Host parameters

| Group | Parameters |
| --- | --- |
| Global, 10 | Scene, Energy, Feel, Swing, Groove, Dynamics, Humanize, Fill, Take, Output |
| Per lane, 7 each | Mute, Level, Pan, Tune, Ring, Brightness, Nudge (±20 ms) |

Energy runs from -50 to +50 and shifts the current scene’s pad position on both axes. It gives automation one simple control for builds. Patterns, instruments and pad positions belong to scenes and live in the saved state, so automation and scenes never fight over the same value.

Save the state as versioned XML. Every later version must open the saved states of all earlier versions, and a test keeps one example of each.

### MIDI notes

Use General MIDI numbers wherever they exist, so that an exported part also plays on other drum kits.

| Notes | Use |
| --- | --- |
| 24 to 29 | Scenes: Verse, Pre, Chorus, Bridge, Break, Outro |
| 39, 54, 56 | Clap, tambourine hit, cowbell |
| 60, 61 | High bongo, low bongo |
| 62, 63, 64 | Conga muffled, conga open high, conga open low |
| 65, 66 | High timbale, low timbale |
| 67, 68 | High agogô, low agogô |
| 69, 70, 82 | Cabasa, maraca, other shakers forward |
| 73, 74, 75 | Short guiro, long guiro, claves |
| 76, 77 | High wood block, low wood block |
| 84 to 87 | Conga slap, bass, heel, toe |
| 88, 89 | Bongo finger, bongo thumb |
| 90 to 92 | Cajón bass, slap, ghost tap |
| 93, 94 | Timbale shell, timbale rimshot |
| 95 to 99 | Tambourine forward, tambourine back, shaker back, snap, muted cowbell |

## Build phases

The work runs in nine phases, and four of them stop for your ears. The order puts the biggest risk first: if the conga, the shaker and the tambourine do not sound good, nothing else matters.

### Phase 0: machine check and empty plugin

- **Build:** confirm Xcode, CMake and Logic; create the repository; build a silent plugin with the final codes and outputs.
- **Done when:** `auval -v aumu Prkk Perk` passes, `pluginval` passes at strictness 10, and Logic opens the plugin as stereo and as multi-output.

### Phase 1: the three hardest sounds

- **Build:** resonator bank, drum skin, particles, the command-line renderer, the measuring tool and the listening page. Copy the recipe tables into `content/recipes.json`. Model the congas with all strokes, the egg shaker, and the bright steel tambourine.
- **Done when:** pitch is within 1%, and decay, centroid and peak time are within 15% of the recipe tables. Sixteen equal hits in a row produce sixteen different waveforms.
- **Stop for listening:** you rate each sound from 1 to 5. The phase ends when all three reach 4.

### Phase 2: groove engine

- **Build:** library parser, checker, tiers, lane rules, phrases, fills, feel, scheduler.
- **Done when:**
  - every library line passes the checker, and a deliberately broken line fails it
  - the stroke list for a bar is identical at block sizes of 32, 64, 441, 1024 and 4096 samples
  - starting at bar 5 gives the same strokes in bar 5 as starting at bar 1
  - with Humanize at 0, shaker peaks land within 3 ms of the grid
  - the drift has a spectral slope between -0.8 and -1.2

### Phase 3: first playable version in Logic

- **Build:** the plugin around both libraries, with plain controls for lanes, patterns, the pad and the three knobs. It uses the sounds from Phase 1.
- **Done when:** cycle, tempo changes, tempo automation, offline bounce and project reload all behave.
- **Stop for listening:** you place it in three of your own songs and say which parts you would keep. This sets the feel offsets and the default knob positions.

### Phase 4: all 29 instruments

- **Build:** the remaining instruments in this order: other tambourines and shakers, bongos, cajón, claps and snaps, claves and wood blocks, timbales, bells, guiro, machine sounds. Then calibrate all levels.
- **Done when:** every measured recipe is within 15%, and accents of all instruments match within 1.5 LU.
- **Stop for listening:** you rate each instrument alone and inside one preset.

### Phase 5: the full window

- **Build:** the interface from the UX section, with preset browser, step editing, undo and mix view.
- **Done when:** the window is readable at 75%, every control works by keyboard, VoiceOver reads every label, and contrast passes WCAG AA. Claude Code sends screenshots.

### Phase 6: working with songs

- **Build:** scenes, Follow MIDI keys, Energy automation, Drag MIDI, lane outputs.
- **Done when:** a dragged MIDI region plays the same strokes back through Perkkari with the lanes off, and a six-scene song arranged with MIDI notes survives save and reload.

### Phase 7: presets

- **Build:** 90 more presets and 12 song sets, generated in batches of 15 with a listening page for each batch.
- **Done when:** all presets pass the checker, their loudness stays within 1.5 LU of each other, and their peaks stay between -10 and -6 dBFS.
- **Stop for listening:** only presets you rate 4 or 5 ship.

### Phase 8: hardening and packaging

- **Build:** real-time safety test with Clang’s RealtimeSanitizer, a one-hour soak test, a state upgrade test, an installer and a short manual.
- **Done when:** a four-lane preset uses less than 5% of one core on an Apple silicon Mac at 48 kHz and 128 samples, and no allocation or lock appears on the audio thread.

### The listening page

Claude Code cannot hear, so this page carries the project. The build creates one HTML file with the rendered sounds embedded, large play buttons and a 1 to 5 rating for each. It works on a phone. A “Copy ratings” button gives you text to paste back into Claude Code.

Add 10 to 20 percussion recordings you like to `references/`. The measuring tool compares decay, brightness and attack against them and suggests changes. The recordings never enter the plugin, so the “no samples” rule holds.

## Risks and open decisions

| Risk | How the plan handles it |
| --- | --- |
| Modelled congas sound like toys | Phase 1 tests them first. If they stay below 4 out of 5 after three rounds, add a second skin model with more modes and a measured body resonance before going on. |
| Claude Code drifts because it cannot hear | Numeric targets, reference recordings and four listening stops |
| Parts feel correct but dull | Phase 3 tests in real songs, and your answers change the library before more presets are made |
| The feature list grows | Anything outside the scope section waits for version 1.1 |
| Logic behaves differently from test hosts | Phase 0 and Phase 3 both end inside Logic |

### Decisions for you

- [ ] **Own use or for sale?** Selling needs a closed-source JUCE licence, an Apple developer account and notarised installers. Your own Mac needs none of these.
- [ ] **Which Mac and which Logic version do you use?** The plan assumes macOS 13 or later.
- [ ] **Which three songs will you test with in Phase 3?** Pick one ballad, one mid-tempo song and one fast song.
- [ ] **What annoys you most in Logic’s Session Player?** I assumed busy patterns and little control over sound. A more exact answer could change the UX section.

## Hand-off to Claude Code

The hand-off folder `perkkari` comes with this plan as a zip file. It holds this plan as `PLAN.md`, the project rules as `CLAUDE.md`, the pattern and preset files, a working library checker, the sound prototype and both drawings.

1. Unzip the folder on the Mac where you use Logic.
2. Install Xcode from the App Store and open it once.
3. Open the folder in Claude Code and paste the prompt below.
4. Start each later phase with “Start Phase N” in a fresh session.

### First prompt

```
Read CLAUDE.md and PLAN.md completely. Then run
python3 tools/lint/check_library.py and confirm that it reports 0 errors.

Start Phase 0. First check this Mac: Xcode, CMake, Logic and the macOS version.
Tell me what is missing before you install anything. Then set up the repository
with JUCE 9.0.7 as a submodule and build the silent plugin.

Stop when the "Done when" list of Phase 0 passes. Show me the auval and
pluginval results, and tell me exactly what to click in Logic to confirm it.
```

### CLAUDE.md

```
# Perkkari

Perkkari is a macOS Audio Unit instrument that plays simple pop percussion parts
in time with the song. It synthesizes every sound. PLAN.md is the full
specification. Read it before you start any phase.

## How to work
- Work on one phase at a time, in the order PLAN.md gives. Finish its
  "Done when" list before you move on.
- At every "Stop for listening", build the listening page, tell me where it is,
  and wait for my ratings.
- You cannot hear. Never claim that something sounds good. Report measurements
  and say what I should listen for.
- If a measurement and my ears disagree, my ears win. Update the recipe and the
  table in PLAN.md.
- Ask me before you change the plan, the plugin codes or the pattern format.

## Hard rules
- The plugin contains no audio recordings. A test fails the build if an audio
  file enters the plugin target.
- src/engine and src/dsp never include JUCE headers.
- The audio thread never allocates, locks, logs or reads files.
- All randomness comes from a hash of take, lane, bar, step and stroke.
- Every pattern and preset passes tools/lint/check_library.py.
- Read parameters from content/. Do not hard-code patterns, presets or recipes.

## Commands to create in Phase 0 and keep working
- make build      build the AU and install it
- make test       unit tests and the library checker
- make validate   auval and pluginval
- make listen     render sounds and build the listening page

## Interface text
Use sentence case and plain words. Name things by what the user gets.
```

## Sources

**Percussion practice and products**

- [MusicRadar: 9 percussion programming tips](https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430)
- [MusicRadar: 10 ways to create better percussion parts](https://www.musicradar.com/tuition/tech/10-ways-to-create-better-percussion-parts-610268)
- [Sound On Sound: percussionists in Logic Pro 10.3.2](https://www.soundonsound.com/techniques/perc-logic-pro-1032)
- [Sound On Sound: Klevgrand Skaka review](https://www.soundonsound.com/reviews/klevgrand-skaka)
- [Audio Modeling: SWAM Percussion Designer](https://audiomodeling.com/products/swam-percussion-designer)
- [KVR forum: too much round robin?](https://www.kvraudio.com/forum/viewtopic.php?p=5360528)

**Groove research, read as abstracts and excerpts**

- [Witek et al. 2014: syncopation, body movement and pleasure](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3989225/)
- [Senn et al. 2016: expert microtiming and groove](https://pmc.ncbi.nlm.nih.gov/articles/PMC5050221)
- [Hennig et al. 2011: fluctuations in human rhythms](https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537)
- [Honing and de Haas 2008: swing and tempo, summarising Friberg and Sundström](https://mcg.uva.nl/mcg-2023/papers/honing-haas-2008.pdf)

**Synthesis and plugin building**

- [Synthesis ToolKit: Shakers class](https://ccrma.stanford.edu/software/stk/classstk_1_1Shakers.html), including its source code and licence
- [MyCongaPlace: conga tuning and spectra](https://mycongaplace.com/forum/eng/viewtopic.php?p=67165), a forum discussion of a graph in Rossing’s “Science of Percussion Instruments”
- [JUCE: licences and prices](https://juce.com/get-juce/), plus the JUCE 9.0.7 source
- [JUCE forum: AU plugins sending audio and MIDI](https://forum.juce.com/t/au-plugin-sending-both-audio-and-midi/57765)
- [JUCE forum: dropping MIDI onto Logic](https://forum.juce.com/t/sequoia-cannot-drop-midi-onto-logic/63841)

The patterns, recipes without a source, feel offsets and default values are my own starting points.
