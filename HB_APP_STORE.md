# Homebrew App Store / Brewstore submission

## Primary: Homebrew App Store (ForTheUsers)

Submit at: https://submit.fortheusers.org/

| Field | Value |
| --- | --- |
| **Console** | Switch |
| **App title** | CecPilot |
| **Author** | manihunny |
| **Category** | Misc |
| **Contact** | GitHub @manihunny |
| **Version** | 1.0 |
| **Licence** | MIT |
| **App URL** | https://github.com/manihunny/CecPilot |
| **Short description** | HDMI-CEC TV remote overlay |
| **Changelog** | Initial public release: TV power, console-only sleep, volume/mute. |

### Detailed description

```
CecPilot is an Ultrahand/Tesla overlay plus Atmosphere sysmodule that controls your TV over HDMI-CEC from a docked Nintendo Switch.

Features:
- TV Off + console sleep
- TV Off only
- Console sleep without turning the TV off
- TV Wake
- Volume up / down / mute (buttons, L/R, D-Pad, stick)

Requires Atmosphere, Ultrahand or Tesla Menu, and a CEC-capable TV. Includes a VI IPS patch so CEC frames are actually transmitted. Reboot after install. UI: English and Russian.
```

### AI disclosure

```
Parts of the project were developed with AI coding assistance; all behavior was tested on hardware.
```

### Images

Upload from `docs/store/`:

| Asset | File | Size |
| --- | --- | --- |
| Banner | `banner-848x208.png` | 848 × 208 |
| Icon | `icon-256x150.png` | 256 × 150 |

Extra screenshots: `screenshot-1.jpg`, `screenshot-2.jpg`.

After listing, new GitHub Releases (`v1.0`, `v1.1`, …) are usually picked up for store updates.

## Brewstore (Sphaira / Switch 2 catalog)

PR to https://github.com/HerXayah/brewstore-repo with `packages/cecpilot/manifest.json` (see `docs/brewstore/manifest.json` in this repo).

Release asset must be `CecPilot-sdout.zip` extracting to SD root (`target`: `sdmc:/`).

## Other discovery channels (optional)

| Place | Why | How |
| --- | --- | --- |
| **GBAtemp** | Main Switch homebrew audience | New topic under Homebrew RELEASE |
| **GameBrew** | Searchable wiki catalog | Request / contribute wiki page linking GitHub releases |
| **GitHub Releases** | Canonical download | Already required for HB App Store / Brewstore |
