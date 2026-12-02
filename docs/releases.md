# CI, releases and the Workshop workflow

What the template's workflows check and publish, the repository settings they need, and what
the team's list asks of a repository made from the template. The one-time Workshop setup (the
item, the Steam session, the environment) is on the site:
[Publish your plugin on the Steam Workshop](https://anvil.happydwarf.dev/docs/plugins/workshop/).

## What does CI check?

`.github/workflows/build.yml` runs on every pull request and every push to `main`. It:

- builds the plugin with warnings as errors;
- runs `anvil check . --format github`: the schemas of the three TOML files, the
  translations and the `symbols.lock` check, as annotations on the files;
- packages both release zips (below) and keeps them as the run's artifact;
- copies the plugin into `workshop/anvil/<id>/` and runs a dry run of
  [paradox-workshop-publish](https://github.com/happy-dwarf-team/paradox-workshop-publish).
  The job summary shows what a release would publish to the Steam Workshop. The job fails
  when the mod would change the game's checksum. It needs no secrets;
- warns about what you have not renamed yet ([Make it yours](../README.md#make-it-yours)).
  The warnings do not fail the build.

`pr-title.yml` checks that each pull request title is a
[Conventional Commit](https://www.conventionalcommits.org/)
([CONTRIBUTING.md](../CONTRIBUTING.md)). The titles become the changelog.

## How is a release made?

`release.yml` runs [release-please](https://github.com/googleapis/release-please):

1. A commit of a type that releases lands on `main` (`feat`, `fix`, …; see
   [CONTRIBUTING.md](../CONTRIBUTING.md)). release-please keeps a release pull request with
   the next version in `version.txt`, `plugin.toml` and `workshop/descriptor.mod`, and
   `CHANGELOG.md`. It needs the [repository settings](#which-repository-settings-does-it-need)
   first.
2. You merge the release pull request. It tags `vX.Y.Z` and creates a **draft** GitHub
   release.
3. `release.yml` checks the release ([below](#why-did-a-release-run-stop)), then attaches
   the assets.
4. With the `RELEASE_PLEASE_TOKEN` secret, `release.yml` publishes the release. Without it,
   publish the draft on GitHub yourself.

| Asset | For |
| --- | --- |
| `<id>-<version>.zip` | players: unpack into `<EU4>/anvil/plugins/` |
| `<id>-windows-x64.zip` | the same zip under a fixed name, for the [Plugins page](https://anvil.happydwarf.dev/docs/plugins/catalog/) and download links |
| `<id>-<version>-workshop.zip` | you: unpack into `Documents/Paradox Interactive/Europa Universalis IV/mod/` and upload the mod with the Paradox launcher |
| `SHA256SUMS.txt` | the hashes; in a public repository the zips also get a build attestation |

### Why did a release run stop?

Before it attaches anything, `release.yml` checks two things:

- **The released commit.** When two pushes come close together, release-please can release
  a later commit than the one the run started from, and the attestation would name the
  wrong one. The run stops before attesting, with nothing attached. Run it again on the tag:
  `gh workflow run release.yml --ref vX.Y.Z`. That run builds, attests, attaches and
  publishes the draft. A release that is already published is never filled again.
- **The manifest.** The plugin zip holds only `<id>/`, and its `plugin.toml` has that `id`,
  the tag's `version` and this repository's URL as `repository`. Otherwise the run fails and
  the draft stays without files. A `repository` left from the template fails here.

## Which repository settings does it need?

On GitHub, under **Settings**:

- **General → Pull Requests:** allow squash merging only, allow auto-merge, automatically
  delete head branches.
- **Rules → Rulesets:**
  - for the default branch: require a pull request and the status checks `windows` and
    `conventional-title`, and block force pushes;
  - for the tags `v*` (target **Tags**, pattern `refs/tags/v*`): restrict updates and
    deletions and block force pushes, with no bypass, so a release tag never moves once it
    exists.
- **General → Releases:** turn on **immutable releases**. Once a release is published, its
  files and its tag can no longer change, so a download link always serves the same bytes.
  `release.yml` attaches the files to the draft before it publishes it, which the setting
  allows. A broken release is fixed by a new version, never by replacing its files.
- **Actions → General → Workflow permissions:** allow GitHub Actions to create and approve
  pull requests. release-please opens its pull request with the workflow token.
- **Optional secret `RELEASE_PLEASE_TOKEN`:** a fine-grained token with contents and pull
  requests write. With it, CI also runs on the release pull request, and `release.yml`
  publishes each release itself, which starts `workshop-publish.yml`. A release published
  with the workflow token starts no workflow.

## What does the Workshop workflow do?

`.github/workflows/workshop-publish.yml` publishes `workshop/` as a Steam Workshop mod with
`pdx-ws`. It is off until the repository variable `WORKSHOP_PUBLISH` is `true`; set it up as
the [site's guide](https://anvil.happydwarf.dev/docs/plugins/workshop/#set-it-up-once) says.

When a release is published, the workflow:

1. waits for your approval in the `steam-workshop` environment;
2. downloads the release's `<id>-<version>.zip` and checks its build attestation
   (`gh attestation verify`), so only the build `release.yml` attested is published. In a
   private repository it checks only the zip's line in `SHA256SUMS.txt`;
3. unpacks it into `workshop/anvil/<id>/`;
4. publishes the mod, with the release notes as the change note.

The mod holds only `descriptor.mod` and `anvil/<id>/` (and the preview image when the
workflow publishes it), which keeps the game's checksum and ironman achievements.
`anvil/<id>/` is not in Git: the workflow fills it from the release. `workshop.toml` sets:

| Key | Effect |
| --- | --- |
| `description = "workshop/description.md"` | every publish replaces the Workshop description with this file. Remove the key to keep the text you write on Steam. |
| `checksum = "keep"` | `pdx-ws` refuses a mod that would change the game's checksum. |
| `client_content = false` | only CI uploads the plugin, from its attested release. Client mode on your computer (`pdx-ws init`, `pdx-ws publish --mode client`) sends the texts, tags and preview, never the content, so a stale build in your working copy never reaches players. Needs `pdx-ws` 1.1.0 or newer. |

**To update the Workshop page between releases,** run the workflow by hand (**Run
workflow** on `main`, with the release's tag). It publishes that release again with
`main`'s `workshop/` folder. The tag must be the release in `workshop/descriptor.mod`, the
latest one, and the `steam-workshop` environment must allow the branch `main` next to the
tags `v*`. Steam keeps the mod's version when its files are unchanged and records no change
note, but it takes the new description.

**When the job fails with exit code 3,** the Steam session has expired. Run
`pdx-ws session export` again, as in
[the guide](https://anvil.happydwarf.dev/docs/plugins/workshop/#set-it-up-once).

## Apply to the team's list

Anvil asks the player to approve each plugin version before it loads. A player who opts in
skips that question for the versions on the team's list, `catalog/trusted.json` in the
Anvil repository: exact versions the Anvil team reviewed, listed by the hash of their plugin
folder. Being listed does not put the plugin in Anvil Manager's catalog.
[`catalog/REVIEW.md`](https://github.com/happy-dwarf-team/anvil/blob/main/catalog/REVIEW.md)
is the whole bar and the review.

A repository made from the template also needs:

- **A public repository** with an OSI-approved license and a way to report security
  problems (`SECURITY.md` or GitHub's private vulnerability reporting). In a private
  repository `release.yml` makes no attestation.
- **The release as `release.yml` makes it.** Keep the file's name and its `publish` job on a
  GitHub-hosted runner. The list names the workflow that attests a version. It checks that
  the plugin zip was built from the tag's commit and holds the `<id>/` folder its
  `plugin.toml` describes, with `repository` set to this repository.
- **Immutable releases and a `v*` tag ruleset**, as in the
  [repository settings](#which-repository-settings-does-it-need). A version published
  before immutable releases were on cannot be listed.
- **Workshop files from the release.** If the plugin is on the Workshop, its `anvil/<id>/`
  there is the release zip's `<id>/` unchanged, as `workshop-publish.yml` uploads it. A
  folder uploaded by hand from your own build has a hash on no list.

To apply, fill in the issue form
[Apply for the trusted list](https://github.com/happy-dwarf-team/anvil/issues/new?template=trusted-list.yml)
in the Anvil repository. A reviewer who is not the author reads the source, and the
maintainer decides. No response time is promised. Every later version is reviewed again
from the diff before it is listed.
