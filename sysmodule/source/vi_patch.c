#include "vi_patch.h"
#include "log.h"

#include <string.h>

#define VI_TITLE_ID 0x010000000000002Dull

/* Next to initiator @PAGE_LA+0x1E0; CPU ignores debug-writes into .text */
#define VOL_UI_OFF 0x1def1e1ull
#define STANDBY_SUPPRESS_OFF 0x1def1e3ull

static Result attachVi(Handle *out_dbg, u64 *out_pid) {
    Result rc = pmdmntInitialize();
    if (R_FAILED(rc)) {
        return rc;
    }

    u64 pid = 0;
    rc = pmdmntGetProcessId(&pid, VI_TITLE_ID);
    if (R_FAILED(rc) || pid == 0) {
        pmdmntExit();
        return R_FAILED(rc) ? rc : MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }

    Handle dbg = INVALID_HANDLE;
    rc = svcDebugActiveProcess(&dbg, pid);
    if (R_FAILED(rc)) {
        pmdmntExit();
        return rc;
    }

    *out_dbg = dbg;
    *out_pid = pid;
    return 0;
}

static void detachVi(Handle dbg) {
    if (dbg != INVALID_HANDLE) {
        svcCloseHandle(dbg);
    }
    pmdmntExit();
}

static bool readVi(Handle dbg, u64 addr, void *buf, size_t size) {
    return R_SUCCEEDED(svcReadDebugProcessMemory(buf, dbg, addr, size));
}

static bool writeVi(Handle dbg, u64 addr, const void *buf, size_t size) {
    return R_SUCCEEDED(svcWriteDebugProcessMemory(dbg, buf, addr, size));
}

static u64 getViModuleBase(u64 pid) {
    u64 base = 0;
    if (R_FAILED(ldrDmntInitialize())) {
        return 0;
    }
    LoaderModuleInfo infos[4];
    s32 count = 0;
    if (R_SUCCEEDED(ldrDmntGetProcessModuleInfo(pid, infos, 4, &count)) && count > 0) {
        base = infos[0].base_address;
    }
    ldrDmntExit();
    return base;
}

/*
 * Do not hold DebugActiveProcess on VI across cec-mgr IPC (deadlock).
 * attach → write → detach only.
 */
void viPatchRelease(void) {
}

Result viPatchWriteVolUi(u8 ui) {
    static u8 s_lastUi = 0xFF;
    static u64 s_base = 0;
    static u64 s_pid = 0;
    if (ui == s_lastUi && s_base != 0) {
        return 0;
    }

    Handle dbg = INVALID_HANDLE;
    u64 pid = 0;
    Result rc = attachVi(&dbg, &pid);
    if (R_FAILED(rc)) {
        return rc;
    }
    u64 base = s_base;
    if (!base || pid != s_pid) {
        base = getViModuleBase(pid);
        if (!base) {
            detachVi(dbg);
            return MAKERESULT(Module_Libnx, LibnxError_NotFound);
        }
        s_base = base;
        s_pid = pid;
    }
    bool ok = writeVi(dbg, base + VOL_UI_OFF, &ui, 1);
    detachVi(dbg);
    if (ok) {
        s_lastUi = ui;
    }
    return ok ? 0 : MAKERESULT(Module_Libnx, LibnxError_BadInput);
}

Result viPatchWriteStandbySuppress(u8 suppress) {
    Handle dbg = INVALID_HANDLE;
    u64 pid = 0;
    Result rc = attachVi(&dbg, &pid);
    if (R_FAILED(rc)) {
        return rc;
    }
    u64 base = getViModuleBase(pid);
    if (!base) {
        detachVi(dbg);
        return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }
    bool ok = writeVi(dbg, base + STANDBY_SUPPRESS_OFF, &suppress, 1);
    u8 back = 0xFF;
    if (ok) {
        (void)readVi(dbg, base + STANDBY_SUPPRESS_OFF, &back, 1);
        ok = (back == suppress);
    }
    detachVi(dbg);
    if (!ok) {
        cecLog("suppress write fail want=%u got=%u", suppress, back);
    }
    return ok ? 0 : MAKERESULT(Module_Libnx, LibnxError_BadInput);
}
