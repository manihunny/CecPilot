# Homebrew App Store submission

Submit at: https://submit.fortheusers.org/

## Form fields (copy-paste)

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

Fill the store form honestly about AI-assisted code. Suggested short line if needed:

```
Parts of the project were developed with AI coding assistance; all behavior was tested on hardware.
```

## Images (required)

Store crops/re-encodes in the browser before upload.

| Asset | Size | Notes |
| --- | --- | --- |
| **Banner** | **848 × 208** | Top of the details page. Prefer a real overlay screenshot + light branding; avoid tiny text. |
| **Icon** | **256 × 150** | List thumbnail. Simple mark / cropped UI; avoid small text. |

### Screenshot workflow

1. Capture the overlay on Switch (Ultrahand → CecPilot, clean UI, status `ready`).
2. Send the PNG/JPG here (or drop into `docs/store/`).
3. We crop/resize to banner 848×208 and icon 256×150.
4. Upload both on the submit form together with the fields above.

Suggested folder once assets exist:

```
docs/store/
  banner-848x208.png
  icon-256x150.png
  screenshot-raw.png   # optional source capture
```

## After listing

New GitHub Releases (`v1.0`, `v1.1`, …) are usually picked up automatically for store updates - no need to resubmit the full form for every version.
