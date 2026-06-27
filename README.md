# OBS Deck

A native OBS plugin that turns your phone into a programmable stream deck.

When OBS starts, the plugin runs a tiny web server. Open its URL on your phone
(same wifi) and you get a grid of buttons. Each button is defined in a
`buttons.json` file you edit — no rebuilding to change buttons.

```
Phone browser ──http──▶ web server (inside OBS) ──▶ OBS / shell / webhook
```

## What a button can do

Edit `buttons.json` (see location below). Each button has a `label`, a `color`,
and an `action`:

| `type`          | fields                                  | does |
|-----------------|-----------------------------------------|------|
| `scene`         | `name`                                  | switch to a scene |
| `toggle_source` | `name`                                  | show/hide a source in the current scene |
| `mute`          | `name`                                  | mute/unmute an audio source |
| `stream`        | `value`: `start`/`stop`/`toggle`        | streaming |
| `record`        | `value`: `start`/`stop`/`toggle`        | recording |
| `shell`         | `command`                               | run a command on your PC |
| `http`          | `method`, `url`, `body`, `content_type` | fire a webhook |

`columns` sets the grid width. Re-focus the phone tab (or pull down) to reload
after editing.

## Build + install (macOS, verified)

One command — builds against a released OBS and installs into your local OBS:

```bash
./scripts/build-and-install.sh
```

It uses the official `obs-plugintemplate` as a build harness (downloads matching
prebuilt `libobs`/`obs-frontend-api`, makes the `.plugin` bundle, ad-hoc signs),
drops our `src/` + `data/` on top, and copies the result to
`~/Library/Application Support/obs-studio/plugins/`. Then **restart OBS**.

Requirements: Xcode, CMake, and `brew install openssl@3` (for HTTPS webhooks).
The script builds **arm64-only** (Apple Silicon) so Homebrew OpenSSL links; for
Intel set `-DCMAKE_OSX_ARCHITECTURES=x86_64` and point `OPENSSL_ROOT_DIR` at an
x86_64 OpenSSL. `cpp-httplib` and `nlohmann/json` are fetched automatically.

> The standalone `CMakeLists.txt` in this repo is a reference; on a normal OBS
> install `libobs` is a framework with no CMake config, so the template-based
> script above is the path that actually works. Windows/Linux: use the template's
> matching preset (`windows-x64` / `ubuntu-x86_64`).

## Run

1. Start OBS. Check the log for `[obs-deck] listening on http://0.0.0.0:4466`.
2. Find your PC's LAN IP (macOS: System Settings ▸ Network).
3. On your phone (same wifi) open `http://<PC-IP>:4466`.
4. Tap buttons. Add it to your home screen for a full-screen app feel.

## Config file location

- macOS: `~/Library/Application Support/obs-studio/plugin_config/obs-deck/buttons.json`
- Windows: `%APPDATA%/obs-studio/plugin_config/obs-deck/buttons.json`
- Linux: `~/.config/obs-studio/plugin_config/obs-deck/buttons.json`

The bundled `data/buttons.json` is the default copied there on first run.

## Notes / footguns

- The server binds `0.0.0.0` so your phone can reach it — anyone on your LAN can
  press buttons. Buttons run by **id**, so the network can only trigger actions
  you defined (no arbitrary command injection), but keep it to a trusted wifi.
- Port `4466` is hardcoded in `src/plugin-main.cpp` (`DECK_PORT`).
