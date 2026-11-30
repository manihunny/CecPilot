#pragma once

#include <switch.h>
#include <stdbool.h>

typedef struct {
    u32 action;
    u32 params[5];
} CecMgrAction;

Result cecMgrInit(void);
void cecMgrExit(void);
bool cecMgrIsOk(void);
Result cecMgrPerformAction(u32 action, const u32 params[5], u32 *out_code);
/* No SD logging - used for volume (avoids noticeable delay). */
Result cecMgrPerformActionQuiet(u32 action, const u32 params[5], u32 *out_code);
Result cecMgrReopen(void);
