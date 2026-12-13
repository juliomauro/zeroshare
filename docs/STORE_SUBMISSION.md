# Publishing ZeroShare to the Cardputer Zero store

Checklist for submitting ZeroShare to the official store
(<https://dev.cardputer.cc>). The listing metadata lives in
[`app-builder.json`](../app-builder.json) (`store` section); the installable
package is the `.deb` built by CPack or by CI.

## What is already prepared

- **Store metadata** in `app-builder.json`:
  - `app_name` **ZeroShare**, `package_name`/`bin_name` **zeroshare**
  - `summary` (under the 80-char limit), long `description`
  - `categories` **["Utilities"]** — confirm/adjust the exact category on the form
  - `license` **MIT**, `source_repo`, `author` (display name **Oruam Oliuj**)
  - `share_code` **ZSHR** — 4 alphanumeric, unique per store; pick another on the
    form if it is taken
  - `permissions` — **`network: true`** (ZeroShare runs a web server); all others
    `false`
- **Icon**: `assets/images/zeroshare_store_256.png` — square 256×256 PNG.
- **Screenshot**: `screenshot/zeroshare_device.png` — the on-device screen
  (320×170), captured on a real device. You can add a browser web-UI screenshot
  (up to 6 total) on the submission form if you want to show the file manager.
- **CI**: `.github/workflows/build-deb.yml` cross-compiles the `.deb` on every
  push/PR (artifact) and attaches it to a GitHub Release when you push a `v*` tag.

## Build the package

```bash
cmake --workflow --preset cp0-cross-package
# -> dist/ZeroShare_<version>_rev1_arm64.deb
```

Or push a tag and let CI build + release it:

```bash
git tag v0.2.0 && git push origin v0.2.0
```

## Submission channels

1. **Web portal** — <https://dev.cardputer.cc>. Sign in with GitHub, upload the
   `.deb`. The page parses it locally and runs a preliminary security report, so
   it flags any package issue before you submit. There is also an edit form to
   update listing text / screenshots / icon later without a new version.
2. **CLI `czdev`** (from the CardputerZero/AppBuilder repo):
   ```bash
   ./czdev login
   ./czdev publish --deb dist/ZeroShare_0.2.0_rev1_arm64.deb
   ```

Package names are first-come, first-served by GitHub login.

> **First release is not auto-merged.** For a brand-new app you must post a short
> video of ZeroShare running on a real device in the PR, and a maintainer merges
> it after watching. Later version updates merge automatically once validation
> passes.

## Package conformance

Built against the store validator's rules
(`CardputerZero/packages` → `install_path_policy.py`):

| Item | Validator rule | Our package |
| --- | --- | --- |
| systemd service | a bundled `*.service` must not run as root | **none shipped** — ZeroShare is on-demand and the server runs as the logged-in user who launched it |
| `.desktop` | **required** at `usr/share/APPLaunch/applications/*.desktop` | `zeroshare.desktop` present |
| executable path | `usr/bin/` is an allowed install root | `usr/bin/zeroshare` |
| bundled server | files under shared dirs must start with the package name | `usr/lib/zeroshare/filebrowser` |
| launcher icons | same rule | `usr/share/APPLaunch/share/images/zeroshare*.png` |
| config | a conffile under `/etc` | `/etc/zeroshare.conf` |
| architecture | `arm64` or `all` | `arm64` |
| Maintainer | must not be a template/M5Stack identity | `Oruam Oliuj <…>` |

## Runtime model

There is **no background service**. APPLaunch runs `/usr/bin/zeroshare` as the
logged-in user; the app starts the bundled File Browser server (no-auth,
quick-setup, fresh DB each launch) for the duration it is on screen and sends it
`SIGTERM` when the user closes the app. Because the app is the logged-in user,
the server can read/write that user's home directory — which a `DynamicUser`
system service could not.

## What only you can do

- The GitHub OAuth login (portal or `czdev`).
- Choosing/confirming the unique `share_code`.
- Recording the on-device demo video for the first-release PR.
