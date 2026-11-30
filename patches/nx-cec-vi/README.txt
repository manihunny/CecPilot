CecPilot VI HDMI-CEC patch (v1.0.0)

Build ID: B259CAB3BE7CD0DDEFB2B50150EB4AA818B4AE72

Required for real CEC TX (volume, standby, wake).
Applies to Atmosphere exefs_patches for VI (010000000000002D).

Vol+/−/Mute = PerformAction 9/11/6
Wake / raw opcodes = action10 + UI byte @PAGE_LA+0x1E1
Console-only sleep = suppress @PAGE_LA+0x1E3 (skip send_standby)
