#include "cec_backend.h"
#include "log.h"
#include "nxcec_ipc.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <switch.h>

static bool g_shouldExit = false;
static u32 g_lastSeq = 0;

void nxCecServiceRequestExit(void) {
    g_shouldExit = true;
}

static void ensureConfigDir(void) {
    mkdir("sdmc:/config", 0777);
    mkdir(NXCEC_SD_DIR, 0777);
    mkdir("/config", 0777);
    mkdir("/config/nx-cec", 0777);
}

static Result executeCmd(const NxCecCmdFile *cmd, NxCecRspFile *rsp) {
    memset(rsp, 0, sizeof(*rsp));
    rsp->magic = NXCEC_RSP_MAGIC;
    rsp->seq = cmd->seq;

    Result rc = 0;
    switch (cmd->cmd) {
        case NxCecIpcCmd_GetApiVersion:
        case NxCecIpcCmd_GetStatus:
            rc = 0;
            break;
        case NxCecIpcCmd_TvStandby:
            rc = cecBackendTvStandby();
            break;
        case NxCecIpcCmd_TvOff:
            rc = cecBackendTvOff();
            break;
        case NxCecIpcCmd_ConsoleSleep:
            rc = cecBackendConsoleSleep();
            break;
        case NxCecIpcCmd_TvWake:
            rc = cecBackendTvWake();
            break;
        case NxCecIpcCmd_VolumeUp:
            rc = cecBackendVolumeUp();
            break;
        case NxCecIpcCmd_VolumeDown:
            rc = cecBackendVolumeDown();
            break;
        case NxCecIpcCmd_Mute:
            rc = cecBackendMute();
            break;
        default:
            rc = MAKERESULT(Module_Libnx, LibnxError_NotFound);
            break;
    }

    rsp->result = rc;
    cecBackendGetStatus(&rsp->status);
    return rc;
}

static bool readCmdPath(const char *path, NxCecCmdFile *cmd) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return false;
    }
    size_t n = fread(cmd, 1, sizeof(*cmd), f);
    fclose(f);
    if (n != sizeof(*cmd) || cmd->magic != NXCEC_CMD_MAGIC) {
        return false;
    }
    if (cmd->seq == 0 || cmd->seq == g_lastSeq) {
        return false;
    }
    return true;
}

static bool readCmd(NxCecCmdFile *cmd) {
    if (readCmdPath(NXCEC_CMD_PATH, cmd)) {
        return true;
    }
    return readCmdPath("/config/nx-cec/cmd.bin", cmd);
}

static void writeRsp(const NxCecRspFile *rsp) {
    FILE *f = fopen(NXCEC_RSP_PATH, "wb");
    if (!f) {
        f = fopen("/config/nx-cec/rsp.bin", "wb");
    }
    if (!f) {
        return;
    }
    fwrite(rsp, 1, sizeof(*rsp), f);
    fflush(f);
    fclose(f);
}

Result nxCecServiceLoop(void) {
    ensureConfigDir();
    cecLog("file IPC loop start");

    remove(NXCEC_CMD_PATH);
    remove("/config/nx-cec/cmd.bin");
    remove("sdmc:/config/nx-cec/cmd.tmp");
    remove("/config/nx-cec/cmd.tmp");
    g_lastSeq = 0;

    {
        NxCecRspFile boot;
        memset(&boot, 0, sizeof(boot));
        boot.magic = NXCEC_RSP_MAGIC;
        boot.seq = 0;
        boot.result = 0;
        cecBackendGetStatus(&boot.status);
        writeRsp(&boot);
    }

    /* Wait for VI before first debug-write. */
    svcSleepThread(3000000000ULL);

    while (!g_shouldExit) {
        NxCecCmdFile cmd;
        if (readCmd(&cmd)) {
            g_lastSeq = cmd.seq;
            cecLog("cmd=%u seq=%u", cmd.cmd, cmd.seq);
            NxCecRspFile rsp;
            executeCmd(&cmd, &rsp);
            writeRsp(&rsp);
            remove(NXCEC_CMD_PATH);
            remove("/config/nx-cec/cmd.bin");
            remove("sdmc:/config/nx-cec/cmd.tmp");
            remove("/config/nx-cec/cmd.tmp");
            if (cecBackendConsumePendingSleep()) {
                cecLog("entered sleep after cmd=%u", cmd.cmd);
                g_lastSeq = 0;
                NxCecRspFile idle;
                memset(&idle, 0, sizeof(idle));
                idle.magic = NXCEC_RSP_MAGIC;
                idle.seq = 0;
                idle.result = 0;
                cecBackendGetStatus(&idle.status);
                writeRsp(&idle);
            }
        }
        svcSleepThread(2000000ULL);
    }

    return 0;
}
