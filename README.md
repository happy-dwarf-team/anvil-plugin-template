# Anvil plugin template

A starting point for an [Anvil](https://github.com/happy-dwarf-team/anvil) plugin for
Europa Universalis IV 1.37.5 (Windows x64: the Steam build and the GOG build 1.37.5.2),
written in C++20 against plugin API 2.

**Step-by-step guide: [Your first plugin](https://anvil.happydwarf.dev/docs/plugins/first-plugin/)**
on anvil.happydwarf.dev, from this template to a release in about 15 minutes.

## What you get

- **An example plugin** that hooks a function (the game-speed object), hooks the middle of
  another one (the return to the main menu) and has one setting. Its symbols are real for
  both builds and verified by digest, so the repository holds no game code.
- **A build** with the Anvil SDK's CMake package, and targets that check the symbols against
  your `eu4.exe` and deploy the plugin into the game.
- **CI** that builds with warnings as errors and checks the plugin without the game.
- **Releases** with release-please: a zip for `anvil/plugins/` and a mod folder, with build
  attestations in a public repository, and optional publishing to the Steam Workshop.
- **Settings and translations** in eight languages, shown in the overlay and Anvil Manager.
- [`examples/campaign-panel`](examples/campaign-panel): a plugin with no game addresses, so
  nothing to port when the game updates. It shows the player's country and wars in a window
  while it is shown, with headings and columns, and needs Anvil 1.29; the [recipe](https://anvil.happydwarf.dev/docs/plugins/recipes/)
  walks through it.

## Requirements

- To build: Windows x64, [Visual Studio 2022](https://visualstudio.microsoft.com/) or its
  Build Tools with **Desktop development with C++** and **C++ CMake tools for Windows**
  (CMake 3.25 or newer), and Git. Run the commands in **Developer PowerShell for VS 2022**.
- To run: EU4 1.37.5 with [Anvil](https://anvil.happydwarf.dev/docs/install/) 1.10 or newer.

## Quick start

Create your repository with **Use this template → Create a new repository** on GitHub, clone
it, rename it as in [Make it yours](#make-it-yours), then build, check and deploy:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DEU4_EXE="C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis IV/eu4.exe" -DEU4_DIR="C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis IV"
cmake --build build --config Release --parallel
cmake --build build --config Release --target my_plugin-check
cmake --build build --config Release --target my_plugin-deploy
```

Close the game before you deploy. Start EU4 and open `<EU4>/anvil/anvil.log`: it lists your
plugin, then its lines `loaded on Anvil …`, the first game-speed object, and one each time you
return to the main menu. Commit `symbols.lock` with `symbols.toml`. The
[guide](https://anvil.happydwarf.dev/docs/plugins/first-plugin/) explains each step and the GOG
check.

## Make it yours

The plugin id is lowercase letters, digits and `-`. CI warns about what is still the template's.

| File | What to change |
| --- | --- |
| `plugin.toml` | `id`, `name`, `entry` (the DLL), `authors`, `description`, `issues`, `repository`, `affects_gameplay` |
| `translations/*.toml` | the description and the setting texts in eight languages: change them together with the English ones (see [what CI requires](docs/plugin.md#what-does-ci-require-of-the-translations)) |
| `CMakeLists.txt` | `project(my_plugin …)`; the target and the `my_plugin-check` and `my_plugin-deploy` targets follow it |
| `workshop/descriptor.mod` | `name`, the mod's name in the launcher and on the Workshop: `<Name> - <what it does>`, e.g. `Bellows - Faster Start, Faster Game` |
| `workshop/description.md` | the Workshop description, from the skeleton, by the [Workshop page convention](https://github.com/happy-dwarf-team/.github/blob/main/docs/workshop-pages.md); replace `OWNER/REPO`, `PLUGIN_ID` and `WORKSHOP_ID`. Outside Happy Dwarf Team, also drop what speaks for the team: **More from Happy Dwarf Team** and the question about the dwarf head |
| `workshop/thumbnail.png` | the Workshop preview, a placeholder. Generate the real one with [tools/workshop-thumbnail](https://github.com/happy-dwarf-team/.github/tree/main/tools/workshop-thumbnail) from your plugin's icon on the Anvil website (add the icon to anvil-website first) |
| `LICENSE` | the copyright holder, or another license |
| `SECURITY.md` | replace it: as it stands, it sends reports to this template |
| `AGENTS.md`, `CLAUDE.md` | the rules for coding agents, written for this template: rewrite or delete them |
| `.github/ISSUE_TEMPLATE/` | nothing needed: the bug form asks your players for `anvil.log`, the game build, the versions and a crash report. Add a hint for narrowing down that fits your plugin, as Bellows asks for the module set to `off` |

## Documentation

- [docs/plugin.md](docs/plugin.md): the template's files, its Steam and GOG symbols, the
  setting, what CI requires of the translations, updating the SDK.
- [docs/releases.md](docs/releases.md): what CI checks, how a release is made, the repository
  settings, the Workshop workflow, applying to the team's list.
- [Plugin docs](https://anvil.happydwarf.dev/docs/plugins/overview/) on anvil.happydwarf.dev:
  the manifest reference, the host API, recipes, the Steam Workshop setup and the Plugins
  page.

## License

[MIT](LICENSE). Change it for your plugin as you like.

Anvil plugin template is an unofficial community project, not affiliated with or endorsed
by Paradox Interactive.
