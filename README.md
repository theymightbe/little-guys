# Little Guys

A little guy who lives in an M-VAVE FM-1. By t. griffiths.

<img src="docs/card.png" width="320" alt="a round blue guy in a wool hat, winking and singing">

An egg asks you to pick one note. That is his key for life. You play to him, he eats it, says something about it and grows up. He plays games with you. At the end he interrupts you, announces a song made from what you played, sings it, and leaves. Then there is another egg.

Pictures, sounds and the whole story: **https://theymightbe.github.io/little-guys/**

## Put him on your FM-1

1. If your FM-1 has projects or samples you want to keep, back them up first. See "Your saved things" below.
2. Download `little-guys-1.1.1.fwsc` from [Releases](../../releases).
3. Install it with a web updater for the FM-1 such as [The Firmware Hub](https://thefirmwarehub.com/), in Chrome or Edge. Don't unplug it while it says "writing".

To get rid of him, install any other firmware the same way. If the FM-1 doesn't start, hold OCT- while you switch it on. It then waits for an update.

## Your saved things

- He keeps his last eight songs in the FM-1's own memory, in the place where other firmwares keep their projects. He can't read their projects or samples, and **he may overwrite them**.
- Another firmware may overwrite his songs in the same way.

## What the knobs and buttons do

| | |
|---|---|
| Keys | The first one hatches him. Then white keys are the notes of his key, black keys are chords, and the last black key is hold |
| PLAY | His kept songs. SELECT or PRESETS turns through them |
| PRESETS | His heater |
| ALGORITHM | His food |
| Knobs 1 to 4 | He doesn't explain those. In paddle pal, any knob but MASTER moves the paddle |
| The 12 buttons over the keys | Drums, when he asks for a beat |
| SAVE, at the egg | Options, progress and reset |
| SELECT, at the egg | Which room he lives in |
| MASTER | Volume |

Notes from a MIDI keyboard work too. Some of his jokes are for grown-ups.

When he asks for a tempo, tap PLAY four to eight times, from 30 to 150 BPM. The screen shows the tempo while you drum. Use the buttons or keys to build a two-bar loop. After the first lap, PLAY finishes it. Keep using HOME for kick drums. Leave the loop empty if you want him to make a beat.

Version 1.1.1 plays your old songs. Use 1.1.1 or later to hear the drums repeat on new recordings.

## Build it yourself

You need Linux (or WSL), Python 3 with Pillow, the JieLi toolchain (`source/tools/get_toolchain.sh`) and the JieLi AC79 SDK.

```
cd source
sh build.sh --release 1.1.1
```

The package appears in `source/build/`. The game is `source/firmware/src/dinghy.c` and the `guy_*.h` files next to it. Everything else is [Dinghy](https://github.com/zvenson/dinghy).

## Licence

GPL-3.0-only, with one part under MPL-2.0. Who made what is in [CREDITS.md](CREDITS.md).

## The website

`index.html`, `404.html`, `css`, `js`, `img`, `fonts` and `audio` are the web page at the address above. `ASSETS.md` says where its pictures and sounds came from.
