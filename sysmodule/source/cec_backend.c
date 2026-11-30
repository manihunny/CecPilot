#include "cec_backend.h"
#include "cec_mgr.h"
#include "log.h"
#include "vi_patch.h"

#include <stdio.h>
#include <string.h>

/*
 * CecPilot 1.0: TV/console power + volume. Sticky suppress for console-only sleep.
 */
#define CEC_UI_IMAGE_VIEW 0x84u /* bit7 | Image View On */

enum {
    CecAction_MuteStub = 6,
    CecAction_VolUpStub = 9,
    CecAction_VolDownStub = 11,
    CecAction_StandbyFlag = 7,
    CecAction_WakeFlag = 8,
    CecAction_UserControl = 10,
};

static u32 g_lastResult = 0;
static u32 g_preferredBackend = NxCecBackend_None;
static bool g_pendingSleep = false;
static bool g_sleepSuppressCec = false;

static Result ensureCecMgr(void) {
    if (cecMgrIsOk()) {
        return 0;
    }
    return cecMgrInit();
}

static void recoverIfClosed(Result rc) {
    if (rc == 0xf601) {
        cecLog("session closed, reopening");
        cecMgrReopen();
    }
}

static Result setPowerFlag(u32 action) {
    if (R_FAILED(ensureCecMgr())) {
        return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
    }
    u32 zeros[5] = {0};
    u32 out = 0;
    Result rc = cecMgrPerformAction(action, zeros, &out);
    recoverIfClosed(rc);
    cecLog("setPowerFlag action=%u rc=0x%x out=0x%x", action, rc, out);
    return rc;
}

static Result sendRawUi(u8 ui) {
    if (R_FAILED(ensureCecMgr())) {
        return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
    }
    Result rc_w = viPatchWriteVolUi(ui);
    if (R_FAILED(rc_w)) {
        return rc_w;
    }
    u32 zeros[5] = {0};
    u32 out = 0;
    Result rc = cecMgrPerformAction(CecAction_UserControl, zeros, &out);
    recoverIfClosed(rc);
    return rc;
}

Result cecBackendInit(void) {
    Result rc_mgr = cecMgrInit();
    g_preferredBackend = cecMgrIsOk() ? NxCecBackend_CecMgr : NxCecBackend_None;
    (void)viPatchWriteStandbySuppress(0);
    cecLog("backend init mgr=0x%x", rc_mgr);
    return cecMgrIsOk() ? 0 : rc_mgr;
}

void cecBackendExit(void) {
    viPatchRelease();
    cecMgrExit();
}

void cecBackendGetStatus(NxCecStatus *out) {
    if (!out) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->api_version = NXCEC_IPC_API_VERSION;
    out->backend = g_preferredBackend;
    out->last_result = g_lastResult;
    if (cecMgrIsOk()) {
        out->flags |= NxCecStatusFlag_CecMgrOk;
    }
    snprintf(out->detail, sizeof(out->detail), "%s", cecMgrIsOk() ? "ok" : "offline");
}

/* am:sys ISystemAppletProxy::GetGlobalStateController = 21 */
enum { AmSysCmd_GetGlobalStateController = 21 };
enum { GscCmd_StartSleepSequence = 2 };
enum {
    SpsmCmd_GetCurrentState = 0,
    SpsmCmd_EmulatePowerButtonBriefly = 12,
};

static Result amStartSleepSequence(void) {
    Service amsys = {0};
    Service gsc = {0};
    Result rc = smGetService(&amsys, "am:sys");
    if (R_FAILED(rc)) {
        return rc;
    }
    rc = serviceDispatch(&amsys, AmSysCmd_GetGlobalStateController,
                         .out_num_objects = 1,
                         .out_objects = &gsc);
    if (R_FAILED(rc)) {
        serviceClose(&amsys);
        return rc;
    }
    u8 flag = 1;
    rc = serviceDispatchIn(&gsc, GscCmd_StartSleepSequence, flag);
    serviceClose(&gsc);
    serviceClose(&amsys);
    return rc;
}

static Result spsmEmulatePowerBrief(void) {
    Result rc = spsmInitialize();
    if (R_FAILED(rc)) {
        return rc;
    }
    rc = serviceDispatch(spsmGetServiceSession(), SpsmCmd_EmulatePowerButtonBriefly);
    spsmExit();
    return rc;
}

static Result enterSystemSleep(void) {
    Result rc = spsmEmulatePowerBrief();
    if (R_SUCCEEDED(rc)) {
        return rc;
    }
    return amStartSleepSequence();
}

bool cecBackendConsumePendingSleep(void) {
    if (!g_pendingSleep) {
        return false;
    }
    g_pendingSleep = false;
    const bool suppress = g_sleepSuppressCec;
    g_sleepSuppressCec = false;

    if (suppress) {
        Result rc_sup = viPatchWriteStandbySuppress(1);
        cecLog("console-only sleep: sticky suppress rc=0x%x", rc_sup);
        svcSleepThread(100000000ULL);
    } else {
        (void)viPatchWriteStandbySuppress(0);
        svcSleepThread(50000000ULL);
    }

    (void)enterSystemSleep();
    return true;
}

static void clearStandbySuppress(void) {
    (void)viPatchWriteStandbySuppress(0);
}

Result cecBackendTvStandby(void) {
    g_pendingSleep = false;
    g_sleepSuppressCec = false;
    clearStandbySuppress();
    Result rc = setPowerFlag(CecAction_StandbyFlag);
    g_lastResult = rc;
    if (R_SUCCEEDED(rc)) {
        g_pendingSleep = true;
    }
    return rc;
}

Result cecBackendTvOff(void) {
    g_pendingSleep = false;
    g_sleepSuppressCec = false;
    clearStandbySuppress();
    Result rc = setPowerFlag(CecAction_StandbyFlag);
    g_lastResult = rc;
    return rc;
}

Result cecBackendConsoleSleep(void) {
    g_pendingSleep = true;
    g_sleepSuppressCec = true;
    g_lastResult = 0;
    (void)viPatchWriteStandbySuppress(1);
    return 0;
}

Result cecBackendTvWake(void) {
    g_pendingSleep = false;
    g_sleepSuppressCec = false;
    clearStandbySuppress();
    (void)setPowerFlag(CecAction_WakeFlag);
    Result rc = sendRawUi(CEC_UI_IMAGE_VIEW);
    g_lastResult = rc;
    return rc;
}

static Result sendVolumeAction(u32 action) {
    if (R_FAILED(ensureCecMgr())) {
        g_lastResult = MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
        return g_lastResult;
    }
    u32 zeros[5] = {0};
    u32 out = 0;
    Result rc = cecMgrPerformActionQuiet(action, zeros, &out);
    recoverIfClosed(rc);
    g_lastResult = R_SUCCEEDED(rc) ? out : rc;
    return rc;
}

Result cecBackendVolumeUp(void) {
    return sendVolumeAction(CecAction_VolUpStub);
}

Result cecBackendVolumeDown(void) {
    return sendVolumeAction(CecAction_VolDownStub);
}

Result cecBackendMute(void) {
    return sendVolumeAction(CecAction_MuteStub);
}
