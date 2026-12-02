# The template's files

What each file of the template is for and how to change it. The step-by-step guide is
[Your first plugin](https://anvil.happydwarf.dev/docs/plugins/first-plugin/). The rules of
each file format are in the
[manifest reference](https://anvil.happydwarf.dev/docs/plugins/manifest/).

## What is in the repository?

| Path | What it is |
| --- | --- |
| `plugin.toml` | the manifest: id, version, API, entry DLL, symbols, settings |
| `symbols.toml` | the game addresses the plugin uses, verified before the DLL loads |
| `symbols.lock` | the result of `anvil check --exe`; CI checks that it is current |
| `settings.toml` | what the player can change |
| `translations/<code>.toml` | the description and the setting texts in eight languages |
| `src/plugin.cpp` | the plugin |
| `CMakeLists.txt` | fetches the Anvil SDK and calls `anvil_add_plugin` |
| `examples/campaign-panel/` | a second plugin, with no game addresses |
| `workshop/descriptor.mod` | the mod descriptor: release-please keeps its `version`, and `pdx-ws init` adds `remote_file_id` |
| `workshop/description.md` | the Workshop description |
| `workshop/thumbnail.png` | the Workshop preview, a placeholder |
| `workshop.toml` | how `pdx-ws` publishes `workshop/` to the Steam Workshop |
| `.github/` | CI, pull request titles, releases, Workshop publishing, issue forms, Dependabot for the pinned actions |
| `docs/` | these pages |

What to rename in each file: [Make it yours](../README.md#make-it-yours). The workflows:
[releases.md](releases.md).

The build writes the plugin folder to `build/plugin/my-plugin/`: `plugin.toml`,
`symbols.toml`, `settings.toml`, `LICENSE` and `my_plugin.dll`. The SDK's `anvil.hpp` (the
C++ wrapper) and `anvil_plugin.h` (the C API underneath) document every host call.

## Which game builds does the example support?

Steam 1.37.5 (`eu4-1.37.5-steam-win64`) and GOG 1.37.5.2 (`eu4-1.37.5.2-gog-win64`).
`symbols.toml` lists both in `builds`, so every symbol you add needs its place in both. The
example's two symbols show the two cases:

| Symbol | Case | How it is written |
| --- | --- | --- |
| `idle_exit` | the same bytes at another address | `sha256` and `size` once, an `rva` per build in `build."<id>" = { rva = … }` |
| `speed_object` | other bytes: it reads a field that is 0x10 lower on GOG | `rva`, `sha256` and `size` in a `[symbol.speed_object.build."<id>"]` table per build |

To support one build only, write `build = "<id>"` instead of `builds` and give `rva`,
`sha256` and `size` in the symbol itself. On the other build Anvil skips the plugin, and the
game starts without it.

How to find a function on GOG:
[Steam and GOG](https://anvil.happydwarf.dev/docs/plugins/first-plugin/#steam-and-gog) in the
guide. Every rule of the format:
[Several builds](https://anvil.happydwarf.dev/docs/plugins/manifest/#several-builds).

## How do I change or remove the setting?

`settings.toml` declares one setting, `log_menu_returns`. `anvil gen` writes
`settings.gen.hpp`, and the code reads the current value with `cfg::log_menu_returns.get()`.
Anvil keeps the player's values in `<EU4>/anvil/data/<id>/settings.toml`.

- **No settings:** remove `settings` from `plugin.toml` and the include of
  `settings.gen.hpp` from `src/plugin.cpp`.
- **Modules, "Advanced" and retired settings:** the commented lines in `settings.toml` show
  these keys. They need `anvil = ">=1.23.0"` in `plugin.toml` and an SDK of 1.23 or newer.
  The [settings reference](https://anvil.happydwarf.dev/docs/plugins/manifest/#settingstoml)
  explains them.

## What does CI require of the translations?

The template has all eight languages (`fr`, `de`, `es`, `zh-Hans`, `zh-Hant`, `ja`, `ko`,
`pl`). CI runs `anvil check --complete-translations`, which fails when a text is missing in
a language.

- **You changed an English text:** change its key and its translation in all eight files.
  The old entry no longer matches, and `anvil check` reports it.
- **Fewer languages:** remove `--complete-translations` from `.github/workflows/build.yml`.
  A missing translation is then a warning.
- **English only:** delete `translations/`.

The file format and what the player sees:
[Translations](https://anvil.happydwarf.dev/docs/plugins/manifest/#translations).

## How do I update the SDK?

`CMakeLists.txt` names the SDK version in one place, the `FetchContent_Declare` of
`anvil_sdk`: a release URL, and its `URL_HASH` from that release's `SHA256SUMS.txt`. A newer
release of the same major version keeps plugins working.

After the change:

1. Delete `build/`, or run a fresh configure.
2. Run the `-check` target with `EU4_EXE` set.
