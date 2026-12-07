# CecPilot

**HDMI-CEC remote for Nintendo Switch** - Tesla / Ultrahand overlay + Atmosphere sysmodule.

Control your TV from the docked Switch: power on/off, console sleep without turning the TV off, and volume up/down/mute over CEC.

UI follows Ultrahand language (**English** / **Russian**).

Requires Atmosphere, a Tesla-compatible overlay loader ([Ultrahand](https://github.com/ppkantorski/Ultrahand-Overlay) or Tesla Menu), and a TV that supports HDMI-CEC.

<p align="center">
  <img src="docs/store/screenshot-1.jpg" alt="CecPilot power" width="640">
</p>

<p align="center">
  <img src="docs/store/screenshot-2.jpg" alt="CecPilot volume" width="640">
</p>

## Features

| Action | What it does |
| --- | --- |
| **TV Off + Sleep** | Put the TV in standby and sleep the console |
| **TV Off** | Standby the TV only |
| **Console Sleep** | Sleep the console without sending CEC Standby (TV stays on) |
| **TV Wake** | Wake the TV (`Image View On`) |
| **Vol + / Vol − / Mute** | CEC user-control volume (also L/R, D-Pad, stick + hold) |

## Install

1. Download the latest [`CecPilot-sdout.zip`](../../releases/latest) from Releases.
2. Extract it to the **root** of the SD card (merge folders).
3. Reboot the console (IPS patches for VI load at boot).
4. Open Ultrahand / Tesla → **CecPilot**.

Layout on SD:

```
atmosphere/contents/00FF0000636563FF/   # sysmodule (boot2)
atmosphere/exefs_patches/nx-cec-vi/     # VI HDMI-CEC IPS (required)
switch/.overlays/cecpilot.ovl
config/nx-cec/                          # optional config / logs
```

### System settings

In OFW / System Settings, enable **Match TV Power State** (or equivalent CEC option) if you want the console and TV to stay in sync for normal power-button sleep. CecPilot’s **Console Sleep** deliberately suppresses that CEC Standby path.

## Requirements

- Atmosphere
- Ultrahand Overlay or Tesla Menu + `nx-ovlloader`
- Docked Switch, HDMI-CEC enabled on the TV
- Firmware whose VI module matches the shipped IPS build ID  
  `B259CAB3BE7CD0DDEFB2B50150EB4AA818B4AE72`  
  (common on recent Atmosphere / HOS builds; if CEC TX does nothing after install, your VI build may differ)

## Build

With [devkitPro](https://devkitpro.org/) Docker:

```bash
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64:latest \
  bash -lc "git config --global --add safe.directory /src && make clean && make all"
```

Or locally with `DEVKITPRO` set: `make all`.

Output: `dist/` ready to copy to the SD root.

Overlay depends on [libtesla](https://github.com/WerWolv/libtesla) under `overlay/libs/libtesla` (cloned by the overlay Makefile if missing).

## Architecture

```
Ultrahand overlay  --cmd.bin-->  CecPilot sysmodule  --cec-mgr-->  VI (patched)
```

- Title ID: `00FF0000636563FF`
- VI (`010000000000002D`) is patched so `PerformAction` actually transmits CEC frames (volume stubs, wake opcode, standby suppress for console-only sleep).

## Logs

If something fails: `sd:/config/nx-cec/log.txt`

## Store listing

See [HB_APP_STORE.md](HB_APP_STORE.md) for Homebrew App Store / Brewstore submission fields and assets.

## License

MIT - see [LICENSE](LICENSE).

## Credits

- Atmosphere, libnx, libtesla / Ultrahand
- Nintendo `cec-mgr` / VI HDMI-CEC path (reverse-engineered for interop)
