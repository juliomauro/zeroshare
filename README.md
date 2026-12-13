<p align="center">
  <img src="assets/images/zeroshare_store_256.png" alt="ZeroShare" width="160" height="160">
</p>

<h1 align="center">ZeroShare</h1>

Share your **M5Stack Cardputer Zero**'s files over the local network, straight
from a browser. No login, nothing to install on the other device.

Open the app on the Zero and it starts a small web file server over your
Wi-Fi/LAN. The device screen shows the address and a **QR code** — scan it with
your phone or type the URL on a laptop — and you get a clean web interface to
**browse, download and upload** files.

## How it works

- The on-screen app wraps the excellent [File Browser](https://github.com/filebrowser/filebrowser)
  server (MIT), bundled as a static ARM64 binary.
- **On-demand:** the server runs *only* while the app is open. Close the app
  (Esc / `` ` `` / q, or the launcher stopping it) and the server shuts down, so
  nothing keeps listening in the background.
- It serves your **home directory** by default, with full download **and** upload.
- No account and no password: the web UI opens straight into the file manager.

> **Security:** there is no authentication, so only use ZeroShare on networks you
> trust. The share stops the moment you close the app.

## On-screen

```
ZeroShare
Local network file share
[ http://192.168.1.50:8090 ]
┌─────────┐   Scan the QR
│  QR     │   or open the
│  code   │   URL above in
└─────────┘   a browser.
              Press ESC to stop
```

## Configuration

`/etc/zeroshare.conf`:

```ini
[application]
port=8090
# Directory to share; empty or "~" = the logged-in user's home.
root=
```

## Build

Cross-compiled for the Cardputer Zero (Linux ARM64) with the pinned toolchain:

```bash
cmake --workflow --preset cp0-cross-package
# -> dist/ZeroShare_<version>_rev1_arm64.deb
```

The build fetches a pinned, checksummed File Browser ARM64 binary via
`scripts/fetch-filebrowser.sh` and packages it under `/usr/lib/zeroshare/`.

## Install on a device

```bash
REMOTE_USER=oruam REMOTE_HOST=zero.oruam.cloud ./deploy.sh
# then on the device:
sudo apt install /home/oruam/ZeroShare_<version>_rev1_arm64.deb
```

The package installs:

- `/usr/bin/zeroshare` — the on-screen app
- `/usr/lib/zeroshare/filebrowser` — the bundled web server
- `/usr/share/APPLaunch/applications/zeroshare.desktop` — launcher entry
- `/usr/share/APPLaunch/share/images/zeroshare*.png` — launcher icons
- `/etc/zeroshare.conf` — configuration

## Store

ZeroShare targets the official Cardputer Zero store (<https://dev.cardputer.cc>).
See [`docs/STORE_SUBMISSION.md`](docs/STORE_SUBMISSION.md).

## License

MIT (see [`LICENSE`](LICENSE)). Bundles File Browser (MIT) and the Nayuki QR Code
generator (MIT); the on-screen text uses the public-domain font8x8.
