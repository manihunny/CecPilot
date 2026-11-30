#include "cec_mgr.h"
#include "log.h"

#include <string.h>

static Service g_cecMgr;
static bool g_cecMgrOk = false;

Result cecMgrInit(void) {
    if (g_cecMgrOk) {
        return 0;
    }
    Result rc = smGetService(&g_cecMgr, "cec-mgr");
    g_cecMgrOk = R_SUCCEEDED(rc);
    cecLog("cec-mgr open: 0x%x ok=%d", rc, g_cecMgrOk);
    return rc;
}

void cecMgrExit(void) {
    if (g_cecMgrOk) {
        serviceClose(&g_cecMgr);
        g_cecMgrOk = false;
    }
}

bool cecMgrIsOk(void) {
    return g_cecMgrOk;
}

Result cecMgrReopen(void) {
    cecMgrExit();
    return cecMgrInit();
}

static Result performActionImpl(u32 action, const u32 params[5], u32 *out_code, bool verbose) {
    if (!g_cecMgrOk) {
        return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
    }

    CecMgrAction in = {0};
    in.action = action;
    if (params) {
        memcpy(in.params, params, sizeof(in.params));
    }

    u32 out = 0;
    Result rc = serviceDispatchInOut(&g_cecMgr, 3, in, out);
    if (out_code) {
        *out_code = out;
    }
    if (verbose) {
        cecLog("PerformAction action=%u rc=0x%x out=0x%x", action, rc, out);
    }
    return rc;
}

Result cecMgrPerformAction(u32 action, const u32 params[5], u32 *out_code) {
    return performActionImpl(action, params, out_code, true);
}

Result cecMgrPerformActionQuiet(u32 action, const u32 params[5], u32 *out_code) {
    return performActionImpl(action, params, out_code, false);
}
