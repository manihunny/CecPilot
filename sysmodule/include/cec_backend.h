#pragma once

#include <switch.h>
#include "nxcec_ipc.h"

Result cecBackendInit(void);
void cecBackendExit(void);

void cecBackendGetStatus(NxCecStatus *out);
Result cecBackendTvStandby(void);
Result cecBackendTvOff(void);
Result cecBackendConsoleSleep(void);
Result cecBackendTvWake(void);
Result cecBackendVolumeUp(void);
Result cecBackendVolumeDown(void);
Result cecBackendMute(void);

/* After writing rsp: put the console to sleep if the command requested it. */
bool cecBackendConsumePendingSleep(void);
