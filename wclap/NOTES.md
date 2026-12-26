# Generative MIDI

A WCLAP port of [GenerativeMIDI](https://github.com/joshband/GenerativeMIDI) by Joshua Band (MIT). It is not an official build.

It is built from the state of `master` on commit `1a8c353`, not from the release v1.0.0: that release ignores the host's tempo and
plays while the host is stopped.

Build: `scripts/build-port.sh ../generative-midi` in `circuit-forge`. No submodules are needed.

## What works

It is a note effect: it sends notes and controllers and has no audio output. It plays while the host's transport runs.

Tried by script in the kit's test page, in Chromium, Firefox and WebKit:

- choosing generators and presets, and what the editor draws for each of the ten generators (that only in Chromium)
- saving, importing, stepping through and deleting presets in the Preset Manager; saved and imported ones are still there after
  reopening
- adding and removing polyrhythm layers and changing their steps, saving and loading the state with the editor open (Chromium)
- exporting a preset, as a download, and all of this while the audio is suspended (Chromium)

The editor was compared with pictures the unchanged original drew natively, for all ten generators.

The notes were compared natively with the unchanged original at that commit: 44.1 to 192 kHz, blocks of 1 to 1000 samples, tempo
changes, jumps, loops, starting within a bar, stopping, loading states and changing patterns while playing, a host without a
transport or tempo. All 484836 events were identical, and every note is ended. After that the timing was corrected where the
original leaves the host's grid (see below), so tempo changes, count-ins and loops that end inside a block now differ on purpose.

## What doesn't

- Preset names longer than 128 characters, or with `/`, `\`, `:` or `..`, are refused, as in the original.
- The user's presets are only kept between sessions if the host gives the plugin a folder.
- The editor opens at 1280x760 each time.
- What the editor shows of the running generator is updated about 30 times a second.

Not tested: the page in a native host, long sessions.

## What was changed

- The editor is left out with `GENERATIVE_MIDI_HEADLESS`: `module.wasm` plays and has no editor, `ui.wasm` holds a second
  processor that is only edited and shown. `struct WebDisplay` is a friend of the engines to copy what the editor draws.
- Polyrhythm layers edited while playing keep their position (`loadFromValueTree (tree, false)`).
- Importing a preset never replaces one of the same name, it numbers the new one. User presets were listed twice after
  a new scan. Names starting with `~` work.
- A tempo change moved all later notes off the beat until the next jump: the time to the next step now follows the tempo.
- A count-in is counted below 0: a start between two sixteenths stays on the grid, and the pattern and the polyrhythm layers begin
  with their first step on beat 0. As in the original, a layer sounds at the end of each of its steps.
- When a loop ends inside a block, its first step is played at the start of the next block instead of getting lost.
- Choosing a Markov order allocates nothing on the audio thread.
- The dialog for saving a preset had no button to save. It has one now, asks before it replaces a preset of the user and refuses
  the factory presets' names.
- Exporting proposes the preset's name as the file name.
- The question before deleting a preset doesn't block, and dialogs draw their own title bar on the web.
- The layer editor follows when a preset or state brings another number of layers.

## Licences in the source tree

The editor draws everything itself. The pictures in `Resources` are not part of the build.
