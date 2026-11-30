#pragma once

#include <switch.h>

/* UI byte @PAGE_LA+0x1E1 (wake / raw opcode) */
Result viPatchWriteVolUi(u8 ui);
/* 1 = skip CEC Standby (console-only sleep) @PAGE_LA+0x1E3 */
Result viPatchWriteStandbySuppress(u8 suppress);
void viPatchRelease(void);
