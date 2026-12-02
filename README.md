# Anvil plugin template

A starting point for an [Anvil](https://github.com/happy-dwarf-team/anvil) plugin for
Europa Universalis IV 1.37.5 (Windows x64, the Steam build and the GOG build 1.37.5.2), written in
C++20 against plugin API 2.
It builds with the Anvil SDK's CMake package, checks the plugin in CI without the game
and releases it as a zip for `anvil/plugins/` and as a mod folder for the Workshop, which
it can also publish to the Steam Workshop.

The example plugin hooks a function (the game-speed object), hooks the middle of another
one (the return to the main menu) and has one setting.

A plugin with no game addresses, so nothing to port when the game updates, is in
[`examples/campaign-panel`](examples/campaign-panel): it reads the player's country and the wars
and shows them in a window, and needs Anvil 1.11. The
[recipe](https://anvil.happydwarf.dev/docs/plugins/recipes/) walks through it.

The plugin uses plugin API 2 and needs [Anvil](https://anvil.happydwarf.dev/docs/install/)
1.7 or newer in the game, the first that reads a `symbols.toml` for several builds. The
[plugin docs](https://anvil.happydwarf.dev/docs/plugins/overview/) cover the manifest, the
host API and publishing.

## Your first plugin in 15 minutes

You need Windows x64, [Visual Studio 2022](https://visualstudio.microsoft.com/) or its
Build Tools with **Desktop development with C++** and its **C++ CMake tools for Windows**
(CMake 3.25 or newer), Git, and EU4 1.37.5 with Anvil installed (`version.dll` next to
`eu4.exe` and the `anvil/` folder).

Run the commands below in **Developer PowerShell for VS 2022** from the Start menu: Visual
Studio's CMake is on the `PATH` there, not in a plain PowerShell.

1. **Create your repository.** On GitHub, **Use this template → Create a new repository**,
   then clone it.

2. **Name your plugin.** Change the names below; the plugin id is lowercase letters,
   digits and `-`.

   | File | What to change |
   | --- | --- |
   | `plugin.toml` | `id`, `name`, `entry` (the DLL), `authors`, `description`, `issues`, `repository`, `affects_gameplay` |
   | `translations/*.toml` | the description and the setting texts in eight languages: change them with the English ones (see [Translations](#translations)) |
   | `CMakeLists.txt` | `project(my_plugin …)`; the target and the `my_plugin-check` and `my_plugin-deploy` targets follow it |
   | `workshop/descriptor.mod` | `name`, the mod's name in the launcher and on the Workshop: `<Name> - <what it does>`, e.g. `Bellows - Faster Start, Faster Game` |
   | `workshop/description.md` | the Workshop description, from the skeleton, by the [Workshop page convention](https://github.com/happy-dwarf-team/.github/blob/main/docs/workshop-pages.md); replace `OWNER/REPO`, `PLUGIN_ID` and `WORKSHOP_ID`. Outside Happy Dwarf Team, also drop what speaks for the team: **More from Happy Dwarf Team** and the question about the dwarf head |
   | `workshop/thumbnail.png` | the Workshop preview: a placeholder. Generate the real one with [tools/workshop-thumbnail](https://github.com/happy-dwarf-team/.github/tree/main/tools/workshop-thumbnail) from your plugin's icon on the Anvil website (add the icon to anvil-website first) |
   | `LICENSE` | the copyright holder, or another license |
   | `SECURITY.md` | replace it: as it stands, it sends reports to this template |
   | `AGENTS.md`, `CLAUDE.md` | the rules for coding agents, written for this template: rewrite or delete them |
   | `.github/ISSUE_TEMPLATE/` | nothing needed: the bug form asks your players for `anvil.log`, the game build, the versions and a crash report; add a hint for narrowing down that fits your plugin, as Bellows asks for the module set to `off` |

3. **Declare your symbols.** Every game address the plugin touches is a
   `[symbol.<name>]` in `symbols.toml`: its `rva`, the `sha256` and `size` of the bytes
   expected there, the `memory` kind and, for a function, its C `signature`. The two
   symbols in the template are real for the Steam 1.37.5 and the GOG 1.37.5.2 `eu4.exe`:
   `builds` lists both, and where a symbol lies or what bytes it has differs, a
   `build."<id>"` table says it per build (see [Steam and GOG](#steam-and-gog)).
   A digest keeps the game's code out of your repository: while you work, write the bytes
   you expect as `bytes = "…"`, and before you commit, run Anvil's
   [`tools/symbols-to-digest.py`](https://github.com/happy-dwarf-team/anvil/blob/main/tools/symbols-to-digest.py)
   on `symbols.toml`, which replaces each `bytes` with `sha256`, `size` and `any`. In
   `note` and comments, describe the game's code by its address and what it does, not by
   names from a debugger. `anvil gen` turns them into
   `symbols.gen.hpp` at build time (`sym::speed_object`), so a hook whose function does
   not match the signature does not compile. The
   [manifest reference](https://anvil.happydwarf.dev/docs/plugins/manifest/#symbolstoml)
   lists every key.

4. **Build.** Point `EU4_EXE` at the game's `eu4.exe` and `EU4_DIR` at its folder:

   ```
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DEU4_EXE="C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis IV/eu4.exe" -DEU4_DIR="C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis IV"
   cmake --build build --config Release --parallel
   ```

   The first configure downloads the SDK archive of the Anvil release. The plugin lands in `build/plugin/my-plugin/`:
   `plugin.toml`, `symbols.toml`, `settings.toml`, `LICENSE` and `my_plugin.dll`.

5. **Check it against the game.**

   ```
   cmake --build build --config Release --target my_plugin-check
   ```

   `anvil check --exe` verifies every symbol against `eu4.exe` (build, bytes, memory,
   instruction boundaries) and rewrites `symbols.lock`, which keeps one `[[check]]` per
   build. With both builds declared, run it once more with the other build's `eu4.exe`
   (or drop the build you cannot check from `builds`):

   ```
   cmake -S . -B build -DEU4_EXE="C:/GOG Games/Europa Universalis IV/eu4.exe"
   cmake --build build --config Release --target my_plugin-check
   ```

   Commit `symbols.lock` with `symbols.toml`: CI has no game, so it fails when the lock
   does not match `symbols.toml`, misses a declared build or says `result = "problems"`.

6. **Deploy.**

   ```
   cmake --build build --config Release --target my_plugin-deploy
   ```

   copies `build/plugin/my-plugin/` to `<EU4>/anvil/plugins/my-plugin/`. Close the game
   first: Windows does not let a loaded DLL be replaced.

7. **Run the game and read `anvil.log`.** Start EU4 as usual (Steam or the launcher)
   and open `<EU4>/anvil/anvil.log`. It lists your plugin with its status and its
   changes, then the plugin's own lines: `loaded on Anvil …`, the first game-speed
   object, and a line each time you return to the main menu. When a symbol does not
   verify, the log names the symbol, and the plugin is skipped while the
   game runs on.

Now replace `src/plugin.cpp` with your own plugin.
[Recipes](https://anvil.happydwarf.dev/docs/plugins/recipes/) has a start that needs no game
addresses at all. The
[Host API](https://anvil.happydwarf.dev/docs/plugins/api/) lists what the host offers,
such as the events and the game date of the standard plugin `anvil-game`. `anvil.hpp` (the
C++ wrapper) and `anvil_plugin.h` (the C API underneath) document every host call.

## Steam and GOG

Anvil knows two builds of EU4 1.37.5: Steam (`eu4-1.37.5-steam-win64`) and GOG 1.37.5.2
(`eu4-1.37.5.2-gog-win64`). A plugin runs only on the builds its `symbols.toml` lists, so
the template lists both, and a new symbol needs its place in both:

- **The same bytes at another address** (`idle_exit`): `sha256` and `size` once, an `rva`
  per build in `build."<id>" = { rva = … }`.
- **Other bytes** (`speed_object` reads a field that is 0x10 lower on GOG): `rva`,
  `sha256` and `size` in a `[symbol.<name>.build."<id>"]` table each. A `values` entry
  whose number differs by build has no `is` and no `anvil gen` constant; read it with
  `Host::value` when the plugin loads.
- **Finding it on GOG:** most functions kept their bytes apart from addresses and some
  offsets, so a disassembler finds them by their code; keep the bytes you compare on your
  own machine. Run the `-check` target with each build's `eu4.exe`.
- **One build only:** write `build = "<id>"` and give `rva`, `sha256` and `size` directly.
  On the other build Anvil skips the plugin and the game starts without it.

The Steam Workshop serves Steam players only; GOG players install the release zip.
[Anvil's design §5.2](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md)
has every rule of the format.

## Settings

`settings.toml` declares what the player can change; `anvil gen` writes
`settings.gen.hpp`, so `cfg::log_menu_returns.get()` reads the current value. Anvil keeps
the player's values in `<EU4>/anvil/data/<id>/settings.toml`. Remove `settings` from
`plugin.toml` and the include from `src/plugin.cpp` when the plugin has none.

From Anvil 1.23 a setting can belong to a module (`module`), be folded under "Advanced"
(`advanced`) and say it does not change the game (`affects_gameplay = false`). A setting
counts in the multiplayer code, and is locked in a multiplayer game, when its module (or,
without `module`, the plugin) changes the game and the setting does not say `false`; a
`key` setting counts only with `affects_gameplay = true`. A setting you replace with a module retires with `[retired.<name>]`,
which sets that module's switch once for the players who had saved a value: its `off` and
`on` lists turn the module off or on, `ironman` and `multiplayer` allow it there. The commented lines in
`settings.toml` show the keys; they need `anvil = ">=1.23.0"` and an SDK of 1.23 or newer.

## Translations

The overlay and Anvil Manager show the plugin's description and setting texts in the
player's language when `translations/<code>.toml` has them: one file per language, `fr`,
`de`, `es`, `zh-Hans`, `zh-Hant`, `ja`, `ko` and `pl`, each a table from the English
words in `plugin.toml` and `settings.toml` to that language's words. A text without a
translation is shown in English; the plugin's name always is. Anvil 1.20 or newer reads
them; an older Anvil ignores the folder, so they need no newer `anvil` in `plugin.toml`.

```toml
status = "draft"            # "checked" once a native speaker checked it
[text]
"Log each return to the menu" = "Noter chaque retour au menu"
```

When you change an English text, change its key and translation in all eight files:
the old entry no longer matches, and `anvil check` reports it. CI runs
`anvil check --complete-translations`, which also fails on a text that is missing in a
language; drop that option in `.github/workflows/build.yml` if your plugin ships fewer
languages (a missing translation is then a warning), or delete `translations/` to show
English everywhere. [Anvil's design §5.4](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md)
has the rules.

## Updating the SDK

The SDK version is the one place `CMakeLists.txt` names: the `FetchContent_Declare` of
`anvil_sdk`: a release URL with its `URL_HASH` from the release's `SHA256SUMS.txt`. A
newer release of the same major version keeps plugins working. After a change, delete `build/` (or run a fresh
configure) and rerun the `-check` target with `EU4_EXE` set.

## CI and releases

`.github/workflows/build.yml` runs on every pull request and push to `main`:

- builds the plugin with warnings as errors;
- runs `anvil check . --format github`: the schemas of the three TOML files and the
  `symbols.lock` check, as annotations on the files;
- packages both release zips (below) and keeps them as the run's artifact;
- copies the plugin into `workshop/anvil/<id>/` and runs a dry run of
  [paradox-workshop-publish](https://github.com/happy-dwarf-team/paradox-workshop-publish):
  the job summary shows what a release would publish to the Steam Workshop, and the job
  fails when the mod would change the game's checksum. It needs no secrets.
- warns, as an annotation, about what you have not renamed yet from step 2 of
  [the first plugin](#your-first-plugin-in-15-minutes). It does not fail the build.

`pr-title.yml` checks that pull request titles follow
[Conventional Commits](https://www.conventionalcommits.org/) (see
[CONTRIBUTING.md](CONTRIBUTING.md)); they become the changelog. `release.yml` runs
[release-please](https://github.com/googleapis/release-please): once the repository settings
below are on and `main` has a commit of a type that releases (see
[CONTRIBUTING.md](CONTRIBUTING.md)), it keeps a release pull request with the next version (in `version.txt`, `plugin.toml` and
`workshop/descriptor.mod`) and `CHANGELOG.md`. Merging it tags `vX.Y.Z` and creates a
**draft** GitHub release with these assets. With the `RELEASE_PLEASE_TOKEN` secret (below),
`release.yml` publishes it once the assets are attached; without it, publish the draft on
GitHub to make the release public:

| Asset | For |
| --- | --- |
| `<id>-<version>.zip` | players: unpack into `<EU4>/anvil/plugins/` |
| `<id>-windows-x64.zip` | the same zip under a fixed name, for the [plugin catalog](https://anvil.happydwarf.dev/docs/plugins/catalog/) and download links |
| `<id>-<version>-workshop.zip` | you: unpack into `Documents/Paradox Interactive/Europa Universalis IV/mod/` and upload the mod with the Paradox launcher |
| `SHA256SUMS.txt` | the hashes; in a public repository the zips also get a build attestation |

Before it attaches anything, `release.yml` checks the release:

- **The released commit.** The attestation names the commit the run started from. When
  two pushes come close together, release-please can release a later commit than that,
  and the attestation would name a commit the zips were not built from. The run then
  stops before attesting, with nothing attached: run it again on the tag with
  `gh workflow run release.yml --ref vX.Y.Z`, which builds, attests, attaches and
  publishes that draft. A release that is published already is never filled again.
- **The manifest.** The plugin zip holds only `<id>/`, and its `plugin.toml` has that `id`,
  the tag's `version` and this repository's URL as `repository`; otherwise the run fails
  and the draft stays without files. A `repository` left from the template fails here.

The Workshop mod holds only `descriptor.mod` and `anvil/<id>/` (and the preview image
when [published from CI](#publish-to-the-steam-workshop)), which keeps the game's
checksum and ironman achievements. Anvil 1.3 and newer load plugins from enabled mods
after the player approves each version
([design §14](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md));
players with an older Anvil install the plugin zip.

Repository settings that make this work (Settings on GitHub):

- **General → Pull Requests:** allow squash merging only, allow auto-merge,
  automatically delete head branches.
- **Rules → Rulesets:** a ruleset for the default branch that requires a pull request and
  the status checks `windows` and `conventional-title`, and blocks force pushes; and a
  ruleset for the tags `v*` (target **Tags**, pattern `refs/tags/v*`) that restricts
  updates and deletions and blocks force pushes, with no bypass, so a release tag never
  moves once it exists.
- **General → Releases:** turn on **immutable releases**. `release.yml` attaches the
  files to the draft before it publishes it, which the setting allows; once a release is
  published, its files and its tag can no longer change, so a download link always
  serves the same bytes. A broken release is fixed by a new version, never by replacing
  its files.
- **Actions → General → Workflow permissions:** allow GitHub Actions to create and approve
  pull requests (release-please opens its pull request with the workflow token).
- Optional secret `RELEASE_PLEASE_TOKEN` (a fine-grained token with contents and pull
  requests write): with it, CI also runs on the release pull request, and `release.yml`
  publishes each release itself, which starts `workshop-publish.yml` (a release published
  with the workflow token starts no workflow).

## Publish to the Steam Workshop

`.github/workflows/workshop-publish.yml` publishes the plugin as a Steam Workshop mod with
[paradox-workshop-publish](https://github.com/happy-dwarf-team/paradox-workshop-publish)
(`pdx-ws`) each time you publish a release. It is off until you turn it on: Anvil loads
plugins from Workshop mods from version 1.3 on, and not every plugin needs a Workshop item.

The mod is the `workshop/` folder (`workshop.toml`): `descriptor.mod`, `thumbnail.png`
and `anvil/<id>/`, the built plugin, which is not in Git. `checksum = "keep"` makes
`pdx-ws` refuse a mod that would change the game's checksum.

Once per plugin:

1. **Install `pdx-ws`** from its
   [releases](https://github.com/happy-dwarf-team/paradox-workshop-publish/releases)
   ([setup guide](https://github.com/happy-dwarf-team/paradox-workshop-publish/blob/main/docs/guide/setup.md)).

2. **Create the Workshop item** on your computer, with Steam running and logged in to the
   account that owns EU4 and will own the item. Build the plugin, copy it into the mod and
   check the plan first:

   ```
   cmake --build build --config Release --parallel
   New-Item -ItemType Directory workshop/anvil -Force
   Copy-Item build/plugin/my-plugin workshop/anvil -Recurse -Force
   pdx-ws plan
   pdx-ws init
   ```

   `pdx-ws init` (client mode, through the Steam client) creates a **private** item with
   the descriptor's name and tags and the preview, uploads the mod and writes the item's
   `remote_file_id` into `workshop/descriptor.mod`. Commit that line through a pull
   request; every later publish finds the item by it. Make the item public on Steam when
   you are ready: publishing never changes its visibility.

3. **Save a Steam session** in a `steam-workshop` environment. Read the
   [security notes](https://github.com/happy-dwarf-team/paradox-workshop-publish/blob/main/docs/guide/security.md)
   first; `session export` asks for your password and Steam Guard code once.

   ```
   gh api --method PUT repos/OWNER/REPO/environments/steam-workshop
   pdx-ws session export --user my_steam_name | gh secret set STEAM_SESSION --env steam-workshop
   gh secret set STEAM_USERNAME --env steam-workshop --body my_steam_name
   ```

   In **Settings → Environments → steam-workshop**, add yourself as a required reviewer
   and allow only the tags `v*`.

   Publishing several plugins from one GitHub organization? One session can serve them all
   as organization secrets limited to those repositories; the environment then keeps no
   secrets of its own but still gates every publish. Every workflow in those repositories
   can read an organization secret, so the
   [setup guide](https://github.com/happy-dwarf-team/paradox-workshop-publish/blob/main/docs/guide/setup.md#several-repositories-in-one-organization) explains when that is acceptable.

4. **Turn publishing on:** `gh variable set WORKSHOP_PUBLISH --body true`.

Then, for each release, edit the release pull request's notes if you like and merge it.
`release.yml` attaches the zips to the draft release and, with `RELEASE_PLEASE_TOKEN`,
publishes it; without the secret, wait until the zips are attached and **publish the
draft** yourself. The publish waits for your approval in the `steam-workshop` environment.
`workshop-publish.yml` downloads the release's `<id>-<version>.zip`, checks its
build attestation (`gh attestation verify`, so exactly the build that `release.yml`
attested is published; in a private repository, only its line in `SHA256SUMS.txt`), unpacks it into `workshop/anvil/<id>/` and publishes the mod, with the release notes as the Workshop change note. `workshop.toml` sets
`description`, so every publish replaces the Workshop description with
`workshop/description.md`; remove that key to keep the text you write on Steam. When the
session expires, the job fails with exit code 3: run `pdx-ws session export` again.

## Apply to the team's list

Anvil asks the player to approve each plugin version before it loads. A player who opts
in skips that question for the versions on the team's list, `catalog/trusted.json` in
the Anvil repository: exact versions the Anvil team reviewed and listed by the hash of
their plugin folder. Being listed does not put the plugin in Anvil Manager's catalog.
[`catalog/REVIEW.md`](https://github.com/happy-dwarf-team/anvil/blob/main/catalog/REVIEW.md)
is the whole bar and the review; what a repository made from the template needs on top
of it:

- **A public repository** with an OSI-approved license and a way to report security
  problems (`SECURITY.md` or GitHub's private vulnerability reporting). In a private one
  `release.yml` makes no attestation.
- **The release as `release.yml` makes it:** keep the file's name and its `publish` job on
  a GitHub-hosted runner. The list names the workflow that attests a version, and checks
  that the plugin zip was built from the tag's commit and holds the `<id>/` folder its
  `plugin.toml` describes, with `repository` set to this repository.
- **Immutable releases and a `v*` tag ruleset**, as in the repository settings under
  [CI and releases](#ci-and-releases). A version published before immutable releases were
  on cannot be listed.
- **Workshop files from the release:** if the plugin is on the Workshop, its `anvil/<id>/`
  there is the release zip's `<id>/` unchanged, as `workshop-publish.yml` uploads it. A
  folder uploaded by hand from your own build has a hash on no list.

Then apply with the issue form in the Anvil repository (its trusted-list form, once it
is there; until then, open an issue). A reviewer who is not the author reads the source,
and the maintainer decides; no response time is promised. Every later version is
reviewed again from the diff before it is listed.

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
| `workshop/descriptor.mod` | the mod descriptor: its `version` is kept by release-please, and `pdx-ws init` adds `remote_file_id` |
| `workshop/thumbnail.png` | the Workshop preview |
| `workshop.toml` | how `pdx-ws` publishes `workshop/` to the Steam Workshop |
| `.github/` | CI, pull request titles, releases, Workshop publishing, Dependabot for the pinned actions |

## License

[MIT](LICENSE). Change it for your plugin as you like.

Anvil plugin template is an unofficial community project, not affiliated with or endorsed
by Paradox Interactive.
