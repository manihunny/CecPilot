#include "cec_backend.h"
#include "log.h"
#include "nxcec_ipc.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <switch.h>

#define INNER_HEAP_SIZE 0x100000

u32 __nx_applet_type = AppletType_None;
u32 __nx_fs_num_sessions = 1;

void __libnx_initheap(void) {
    static u8 inner_heap[INNER_HEAP_SIZE];
    extern void *fake_heap_start;
    extern void *fake_heap_end;
    fake_heap_start = inner_heap;
    fake_heap_end = inner_heap + sizeof(inner_heap);
}

void __appInit(void) {
    Result rc = smInitialize();
    if (R_FAILED(rc)) {
        diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_SM));
    }

    rc = setsysInitialize();
    if (R_SUCCEEDED(rc)) {
        SetSysFirmwareVersion fw;
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) {
            hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro));
        }
        setsysExit();
    }

    rc = fsInitialize();
    if (R_FAILED(rc)) {
        diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_FS));
    }
    fsdevMountSdmc();
}

void __appExit(void) {
    fsdevUnmountAll();
    fsExit();
}

Result nxCecServiceLoop(void);

static void writeRspMarker(const char *detail, Result result) {
    mkdir("sdmc:/config", 0777);
    mkdir(NXCEC_SD_DIR, 0777);
    mkdir("/config", 0777);
    mkdir("/config/nx-cec", 0777);

    NxCecRspFile rsp;
    memset(&rsp, 0, sizeof(rsp));
    rsp.magic = NXCEC_RSP_MAGIC;
    rsp.seq = 0;
    rsp.result = result;
    rsp.status.api_version = NXCEC_IPC_API_VERSION;
    rsp.status.backend = NxCecBackend_None;
    if (detail) {
        snprintf(rsp.status.detail, sizeof(rsp.status.detail), "%s", detail);
    }

    FILE *f = fopen(NXCEC_RSP_PATH, "wb");
    if (!f) {
        f = fopen("/config/nx-cec/rsp.bin", "wb");
    }
    if (f) {
        fwrite(&rsp, 1, sizeof(rsp), f);
        fflush(f);
        fclose(f);
    }

    FILE *lf = fopen(NXCEC_LOG_PATH, "a");
    if (!lf) {
        lf = fopen("/config/nx-cec/log.txt", "a");
    }
    if (lf) {
        fprintf(lf, "marker: %s rc=0x%x sizeof_rsp=%u\n", detail ? detail : "", result, (unsigned)sizeof(NxCecRspFile));
        fflush(lf);
        fclose(lf);
    }
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    writeRspMarker("alive", 0);

    cecLogInit();
    cecLog("CecPilot sysmodule start v1.0.0");

    Result rc = cecBackendInit();
    cecLog("cecBackendInit: 0x%x", rc);

    {
        NxCecRspFile rsp;
        memset(&rsp, 0, sizeof(rsp));
        rsp.magic = NXCEC_RSP_MAGIC;
        rsp.result = rc;
        cecBackendGetStatus(&rsp.status);
        FILE *f = fopen(NXCEC_RSP_PATH, "wb");
        if (!f) {
            f = fopen("/config/nx-cec/rsp.bin", "wb");
        }
        if (f) {
            fwrite(&rsp, 1, sizeof(rsp), f);
            fflush(f);
            fclose(f);
        }
    }

    nxCecServiceLoop();

    cecBackendExit();
    cecLog("CecPilot sysmodule exit");
    return 0;
}
