# The plugin's files

What each file of the template does and how to change it: the builds, the settings, the translations and the SDK. The step-by-step guide is [Your first plugin](https://anvil.happydwarf.dev/docs/plugins/first-plugin/).

## Files

| Path | What |
| --- | --- |
| `plugin.toml` | the manifest: id, version, API, entry DLL, symbols, settings |
| `symbols.toml` | the game addresses the plugin uses, verified before the DLL loads |
| `symbols.lock` | the result of `anvil check --exe`; CI checks it is current |
| `settings.toml` | the player's settings |
| `translations/<code>.toml` | the description and the setting texts in eight languages |
| `src/plugin.cpp` | the plugin |
| `CMakeLists.txt` | fetches the Anvil SDK and calls `anvil_add_plugin` |
| `workshop/descriptor.mod` | the mod descriptor: release-please keeps its `version`, and `pdx-ws init` adds `remote_file_id` |
| `workshop/thumbnail.png` | the Workshop preview |
| `workshop.toml` | how `pdx-ws` publishes `workshop/` to the Steam Workshop |
| `.github/` | CI, pull request titles, releases, Workshop publishing, Dependabot for the pinned actions |
| `docs/` | these pages |

The build writes the plugin folder to `build/plugin/my-plugin/`: `plugin.toml`,
`symbols.toml`, `settings.toml`, `LICENSE` and `my_plugin.dll`. `anvil.hpp` (the C++
wrapper) and `anvil_plugin.h` (the C API underneath) in the SDK document every host call.

## Steam and GOG

Anvil knows two builds of EU4 1.37.5: Steam (`eu4-1.37.5-steam-win64`) and GOG 1.37.5.2
(`eu4-1.37.5.2-gog-win64`). A plugin runs only on the builds its `symbols.toml` lists.
The template lists both, so a new symbol needs its place in both:

- **The same bytes at another address** (`idle_exit`): `sha256` and `size` once, an `rva`
  per build in `build."<id>" = { rva = … }`.
- **Other bytes** (`speed_object` reads a field that is 0x10 lower on GOG): `rva`,
  `sha256` and `size` in a `[symbol.<name>.build."<id>"]` table each. A `values` entry
  whose number differs by build has no `is` and no `anvil gen` constant; read it with
  `Host::value` when the plugin loads.
- **Finding it on GOG:** most functions kept their bytes apart from addresses and some
  offsets, so a disassembler finds them by their code. Keep the bytes you compare on your
  own machine, and run the `-check` target with each build's `eu4.exe`.
- **One build only:** write `build = "<id>"` and give `rva`, `sha256` and `size`
  directly. On the other build Anvil skips the plugin and the game starts without it.

The Steam Workshop serves Steam players only; GOG players install the release zip.
[Anvil's design §5.2](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md)
has every rule of the format.

## Settings

`settings.toml` declares what the player can change. `anvil gen` writes
`settings.gen.hpp`, so `cfg::log_menu_returns.get()` reads the current value. Anvil keeps
the player's values in `<EU4>/anvil/data/<id>/settings.toml`. If the plugin has no
settings, remove `settings` from `plugin.toml` and the include from `src/plugin.cpp`.

The commented lines in `settings.toml` show the module keys, which need
`anvil = ">=1.23.0"` and an SDK of 1.23 or newer: `module` puts a setting in a module,
`advanced` folds it under "Advanced", `affects_gameplay = false` says it does not change
the game, and `[retired.<name>]` turns a setting you replace with a module into that
module's switch, once, for the players who had saved a value. A setting counts in the
multiplayer code, and is locked in a multiplayer game, when its module (or, without
`module`, the plugin) changes the game and the setting does not say `false`; a `key`
setting counts only with `affects_gameplay = true`. The
[settings reference](https://anvil.happydwarf.dev/docs/plugins/manifest/#settingstoml)
has the `off`, `on`, `ironman` and `multiplayer` lists of a retired setting.

## Translations

The overlay and Anvil Manager show the plugin's description and setting texts in the
player's language when `translations/<code>.toml` has them. There is one file per
language (`fr`, `de`, `es`, `zh-Hans`, `zh-Hant`, `ja`, `ko`, `pl`), each a table from
the English words in `plugin.toml` and `settings.toml` to that language's words. A text
without a translation is shown in English; the plugin's name always is. Anvil 1.20 or
newer reads them and an older one ignores the folder, so they need no newer `anvil` in
`plugin.toml`.

```toml
status = "draft"            # "checked" once a native speaker checked it
[text]
"Log each return to the menu" = "Noter chaque retour au menu"
```

When you change an English text, change its key and translation in all eight files: the
old entry no longer matches, and `anvil check` reports it. CI runs
`anvil check --complete-translations`, which also fails on a text missing in a language.
If your plugin ships fewer languages, drop that option in `.github/workflows/build.yml`
(a missing translation is then a warning), or delete `translations/` to show English
everywhere. [Anvil's design §5.4](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md)
has the rules.

## Updating the SDK

`CMakeLists.txt` names the SDK version in one place, the `FetchContent_Declare` of
`anvil_sdk`: a release URL with its `URL_HASH` from the release's `SHA256SUMS.txt`. A
newer release of the same major version keeps plugins working. After a change, delete
`build/` (or run a fresh configure) and rerun the `-check` target with `EU4_EXE` set.
