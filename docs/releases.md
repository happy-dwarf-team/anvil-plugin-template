# CI, releases and the Steam Workshop

What the template's workflows check and publish, the repository settings they need, publishing to the Steam Workshop and applying to the team's list.

## CI and releases

`.github/workflows/build.yml` runs on every pull request and push to `main`. It:

- builds the plugin with warnings as errors;
- runs `anvil check . --format github`: the schemas of the three TOML files and the
  `symbols.lock` check, as annotations on the files;
- packages both release zips (below) and keeps them as the run's artifact;
- copies the plugin into `workshop/anvil/<id>/` and runs a dry run of
  [paradox-workshop-publish](https://github.com/happy-dwarf-team/paradox-workshop-publish).
  The job summary shows what a release would publish to the Steam Workshop, and the job
  fails when the mod would change the game's checksum. It needs no secrets;
- warns, as an annotation, about what you have not renamed yet (see
  [Make it yours](../README.md#make-it-yours)). It does not fail the build.

`pr-title.yml` checks that pull request titles follow
[Conventional Commits](https://www.conventionalcommits.org/) (see
[CONTRIBUTING.md](../CONTRIBUTING.md)); they become the changelog.

`release.yml` runs [release-please](https://github.com/googleapis/release-please). Once
the repository settings below are on and `main` has a commit of a type that releases
(see [CONTRIBUTING.md](../CONTRIBUTING.md)), it keeps a release pull request with the next
version (in `version.txt`, `plugin.toml` and `workshop/descriptor.mod`) and
`CHANGELOG.md`. Merging it tags `vX.Y.Z` and creates a **draft** GitHub release with
these assets:

| Asset | For |
| --- | --- |
| `<id>-<version>.zip` | players: unpack into `<EU4>/anvil/plugins/` |
| `<id>-windows-x64.zip` | the same zip under a fixed name, for the [plugin catalog](https://anvil.happydwarf.dev/docs/plugins/catalog/) and download links |
| `<id>-<version>-workshop.zip` | you: unpack into `Documents/Paradox Interactive/Europa Universalis IV/mod/` and upload the mod with the Paradox launcher |
| `SHA256SUMS.txt` | the hashes; in a public repository the zips also get a build attestation |

With the `RELEASE_PLEASE_TOKEN` secret (below), `release.yml` publishes the release once
the assets are attached. Without it, publish the draft on GitHub to make the release
public.

Before it attaches anything, `release.yml` checks the release:

- **The released commit.** When two pushes come close together, release-please can
  release a later commit than the one the run started from, which the attestation would
  name. The run then stops before attesting, with nothing attached. Run it again on the
  tag with `gh workflow run release.yml --ref vX.Y.Z`, which builds, attests, attaches
  and publishes that draft. A release that is already published is never filled again.
- **The manifest.** The plugin zip holds only `<id>/`, and its `plugin.toml` has that
  `id`, the tag's `version` and this repository's URL as `repository`. Otherwise the run
  fails and the draft stays without files. A `repository` left from the template fails
  here.

The Workshop mod holds only `descriptor.mod` and `anvil/<id>/` (and the preview image
when [published from CI](#publish-to-the-steam-workshop)), which keeps the game's
checksum and ironman achievements. Anvil loads plugins from enabled mods after the player
approves each version
([design §14](https://github.com/happy-dwarf-team/anvil/blob/main/docs/design.md)).

Repository settings that make this work (Settings on GitHub):

- **General → Pull Requests:** allow squash merging only, allow auto-merge,
  automatically delete head branches.
- **Rules → Rulesets:** a ruleset for the default branch that requires a pull request and
  the status checks `windows` and `conventional-title`, and blocks force pushes; and a
  ruleset for the tags `v*` (target **Tags**, pattern `refs/tags/v*`) that restricts
  updates and deletions and blocks force pushes, with no bypass, so a release tag never
  moves once it exists.
- **General → Releases:** turn on **immutable releases**. `release.yml` attaches the
  files to the draft before it publishes it, which the setting allows. Once a release is
  published, its files and its tag can no longer change, so a download link always serves
  the same bytes. A broken release is fixed by a new version, never by replacing its
  files.
- **Actions → General → Workflow permissions:** allow GitHub Actions to create and approve
  pull requests (release-please opens its pull request with the workflow token).
- Optional secret `RELEASE_PLEASE_TOKEN` (a fine-grained token with contents and pull
  requests write): with it, CI also runs on the release pull request, and `release.yml`
  publishes each release itself, which starts `workshop-publish.yml` (a release published
  with the workflow token starts no workflow).

## Publish to the Steam Workshop

`.github/workflows/workshop-publish.yml` publishes the plugin as a Steam Workshop mod with
[paradox-workshop-publish](https://github.com/happy-dwarf-team/paradox-workshop-publish)
(`pdx-ws`) each time you publish a release. It is off until you turn it on, since not
every plugin needs a Workshop item.

The mod is the `workshop/` folder (`workshop.toml`): `descriptor.mod`, `thumbnail.png`
and `anvil/<id>/`, the built plugin, which is not in Git. `checksum = "keep"` makes
`pdx-ws` refuse a mod that would change the game's checksum. `client_content = false`
lets only CI upload the plugin, from its attested release: client mode on your computer
(`pdx-ws init`, `pdx-ws publish --mode client`) sends the texts, tags and preview, never
the content, so a stale build in your working copy never reaches players.

Once per plugin:

1. **Install `pdx-ws`** 1.1.0 or newer from its
   [releases](https://github.com/happy-dwarf-team/paradox-workshop-publish/releases)
   ([setup guide](https://github.com/happy-dwarf-team/paradox-workshop-publish/blob/main/docs/guide/setup.md)).

2. **Create the Workshop item** on your computer, with Steam running and logged in to the
   account that owns EU4 and will own the item. The item starts with placeholder content,
   the descriptor and the preview: `pdx-ws init` refuses a mod that holds `anvil/`, so
   remove a build you copied there and check the plan first:

   ```
   Remove-Item workshop/anvil -Recurse -Force -ErrorAction Ignore
   pdx-ws plan
   pdx-ws init
   ```

   `pdx-ws init` (client mode, through the Steam client) creates a **private** item with
   the descriptor's name and tags and the preview, uploads the placeholder and writes the
   item's `remote_file_id` into `workshop/descriptor.mod`. Commit that line through a pull
   request; every later publish finds the item by it. The plugin arrives with the first
   release that `workshop-publish.yml` publishes. Make the item public on Steam after
   that: publishing never changes its visibility.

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

   Several plugins in one GitHub organization can share one session as organization
   secrets limited to those repositories. The environment then keeps no secrets of its
   own but still gates every publish. Every workflow in those repositories can read an
   organization secret, so the
   [setup guide](https://github.com/happy-dwarf-team/paradox-workshop-publish/blob/main/docs/guide/setup.md#several-repositories-in-one-organization)
   explains when that is acceptable.

4. **Turn publishing on:** `gh variable set WORKSHOP_PUBLISH --body true`.

Then, for each release, edit the release pull request's notes if you like and merge it.
`release.yml` attaches the zips to the draft release and, with `RELEASE_PLEASE_TOKEN`,
publishes it; without the secret, wait until the zips are attached and **publish the
draft** yourself. The publish waits for your approval in the `steam-workshop`
environment. `workshop-publish.yml` then downloads the release's `<id>-<version>.zip`,
checks its build attestation so only the build `release.yml` attested is published
(`gh attestation verify`; in a private repository, only its line in `SHA256SUMS.txt`),
unpacks it into `workshop/anvil/<id>/` and publishes the mod
with the release notes as the change note. `workshop.toml` sets `description`, so every publish replaces the Workshop description
with `workshop/description.md`; remove that key to keep the text you write on Steam. When
the session expires, the job fails with exit code 3: run `pdx-ws session export` again.

## Apply to the team's list

Anvil asks the player to approve each plugin version before it loads. A player who opts
in skips that question for the versions on the team's list, `catalog/trusted.json` in
the Anvil repository: exact versions the Anvil team reviewed and listed by the hash of
their plugin folder. Being listed does not put the plugin in Anvil Manager's catalog.
[`catalog/REVIEW.md`](https://github.com/happy-dwarf-team/anvil/blob/main/catalog/REVIEW.md)
is the whole bar and the review. A repository made from the template also needs:

- **A public repository** with an OSI-approved license and a way to report security
  problems (`SECURITY.md` or GitHub's private vulnerability reporting). In a private one
  `release.yml` makes no attestation.
- **The release as `release.yml` makes it.** Keep the file's name and its `publish` job
  on a GitHub-hosted runner. The list names the workflow that attests a version, and
  checks that the plugin zip was built from the tag's commit and holds the `<id>/` folder
  its `plugin.toml` describes, with `repository` set to this repository.
- **Immutable releases and a `v*` tag ruleset**, as in the repository settings under
  [CI and releases](#ci-and-releases). A version published before immutable releases
  were on cannot be listed.
- **Workshop files from the release.** If the plugin is on the Workshop, its
  `anvil/<id>/` there is the release zip's `<id>/` unchanged, as `workshop-publish.yml`
  uploads it. A folder uploaded by hand from your own build has a hash on no list.

Then apply with the issue form in the Anvil repository (its trusted-list form, once it
is there; until then, open an issue). A reviewer who is not the author reads the source,
and the maintainer decides; no response time is promised. Every later version is
reviewed again from the diff before it is listed.
