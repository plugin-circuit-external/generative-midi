# Generative MIDI

A WCLAP port of [GenerativeMIDI](https://github.com/joshband/GenerativeMIDI) by Joshua Band (MIT). It is not an official build.

It is built from the state of `master` on commit `1a8c353`, not from the release v1.0.0: that release ignores the host's tempo and
plays while the host is stopped.

Build: `scripts/build-port.sh ../generative-midi` in `circuit-forge`. No submodules are needed.

## What works

It is a note effect: it sends notes and controllers and has no audio output. It plays while the host's transport runs.

Tried by script in the kit's test page, in Chromium, Firefox and WebKit:

- choosing generators and presets, and what the editor draws for each of the ten generators (that only in Chromium)
- importing, stepping through and deleting presets in the Preset Manager; imported ones are still there after reopening
- adding and removing polyrhythm layers and changing their steps, saving and loading the state with the editor open (Chromium)
- exporting a preset, as a download, and all of this while the audio is suspended (Chromium)

The editor was compared with pictures the unchanged original drew natively, for all ten generators.

The notes were compared natively with the unchanged original at that commit: 44.1 to 192 kHz, blocks of 1 to 1000 samples, tempo
changes, jumps, loops, starting within a bar, stopping, loading states and changing patterns while playing, a host without a
transport or tempo. All 484836 events are identical, and every note is ended.

## What doesn't

- Presets can't be saved from the editor: the original's Save dialog has no button for it. Import and Export work.
- Preset names longer than 128 characters, or with `/`, `\`, `:` or `..`, are refused, as in the original.
- Imported presets are only kept between sessions if the host gives the plugin a folder.
- The editor opens at 1280x760 each time.
- What the editor shows of the running generator is updated about 30 times a second.

Not tested: the page in a native host, long sessions.

## What was changed

- The editor is left out with `GENERATIVE_MIDI_HEADLESS`: `module.wasm` plays and has no editor, `ui.wasm` holds a second
  processor that is only edited and shown. `struct WebDisplay` is a friend of the engines to copy what the editor draws.
- Polyrhythm layers edited while playing keep their position (`loadFromValueTree (tree, false)`).
- Importing a preset never replaces one of the same name, it numbers the new one. User presets were listed twice after
  a new scan. Names starting with `~` work.
- Exporting proposes the preset's name as the file name.
- The question before deleting a preset doesn't block, and dialogs draw their own title bar on the web.
- The layer editor follows when a preset or state brings another number of layers.

## Licences in the source tree

The editor draws everything itself. The pictures in `Resources` are not part of the build.
