#pragma once

#include "nxcec_ipc.h"

#include <cstring>
#include <switch.h>
#include <sys/stat.h>

namespace nxcec {

constexpr int PollAttempts = 80;
constexpr u64 PollDelayNs = 2000000ULL; /* 2ms */

inline void ensureDir() {
    mkdir("sdmc:/config", 0777);
    mkdir(NXCEC_SD_DIR, 0777);
}

inline u32 nextSeq() {
    /*
     * After close(), the overlay reloads and static counters reset to 1.
     * The sysmodule keeps g_lastSeq across sleep, so a second cmd with seq=1
     * would be ignored and an old rsp.bin could false-match. Mix in the tick.
     */
    static u32 n = 0;
    n++;
    u32 tick = (u32)armGetSystemTick();
    u32 s = (tick ^ (n * 0x9E3779B9u));
    return s ? s : 1u;
}

inline bool readRspFrom(const char *path, NxCecRspFile &out) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return false;
    }
    const size_t n = fread(&out, 1, sizeof(out), f);
    fclose(f);
    return n == sizeof(out) && out.magic == NXCEC_RSP_MAGIC;
}

inline bool readRsp(NxCecRspFile &out) {
    if (readRspFrom(NXCEC_RSP_PATH, out)) {
        return true;
    }
    return readRspFrom("/config/nx-cec/rsp.bin", out);
}

inline bool isAlive() {
    NxCecRspFile rsp{};
    return readRsp(rsp);
}

/* FAT often fails fopen right after remove - write via tmp + rename with retries. */
inline bool writeCmdAtomic(const NxCecCmdFile &file) {
    static const char *kTmp[] = {"sdmc:/config/nx-cec/cmd.tmp", "/config/nx-cec/cmd.tmp"};
    static const char *kFin[] = {NXCEC_CMD_PATH, "/config/nx-cec/cmd.bin"};

    for (int attempt = 0; attempt < 10; attempt++) {
        if (attempt > 0) {
            svcSleepThread(30000000ULL);
        }
        for (int pi = 0; pi < 2; pi++) {
            remove(kTmp[pi]);
            remove(kFin[pi]);

            FILE *f = fopen(kTmp[pi], "wb");
            if (!f) {
                continue;
            }
            const size_t n = fwrite(&file, 1, sizeof(file), f);
            fflush(f);
            fclose(f);
            if (n != sizeof(file)) {
                remove(kTmp[pi]);
                continue;
            }

            remove(kFin[pi]);
            if (rename(kTmp[pi], kFin[pi]) == 0) {
                return true;
            }

            f = fopen(kFin[pi], "wb");
            if (!f) {
                remove(kTmp[pi]);
                continue;
            }
            const size_t n2 = fwrite(&file, 1, sizeof(file), f);
            fflush(f);
            fclose(f);
            remove(kTmp[pi]);
            if (n2 == sizeof(file)) {
                return true;
            }
        }
    }
    return false;
}

inline Result sendCmdFire(u32 cmd) {
    ensureDir();
    if (!isAlive()) {
        return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }
    NxCecCmdFile file{};
    file.magic = NXCEC_CMD_MAGIC;
    file.cmd = cmd;
    file.seq = nextSeq();
    if (!writeCmdAtomic(file)) {
        return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }
    return 0;
}

inline Result sendCmd(u32 cmd, NxCecRspFile &rspOut, int attempts = PollAttempts) {
    ensureDir();
    if (!isAlive()) {
        return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }

    NxCecCmdFile file{};
    file.magic = NXCEC_CMD_MAGIC;
    file.cmd = cmd;
    file.seq = nextSeq();
    if (!writeCmdAtomic(file)) {
        return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    }

    for (int i = 0; i < attempts; i++) {
        svcSleepThread(PollDelayNs);
        NxCecRspFile rsp{};
        if (readRsp(rsp) && rsp.seq == file.seq) {
            rspOut = rsp;
            return rsp.result;
        }
    }
    return MAKERESULT(Module_Libnx, LibnxError_Timeout);
}

inline Result getStatus(NxCecStatus &status) {
    NxCecRspFile rsp{};
    if (readRsp(rsp)) {
        status = rsp.status;
        return 0;
    }
    std::memset(&status, 0, sizeof(status));
    return MAKERESULT(Module_Libnx, LibnxError_NotFound);
}

inline Result tvStandby() {
    NxCecRspFile rsp{};
    return sendCmd(NxCecIpcCmd_TvStandby, rsp, 100);
}

inline Result tvOff() {
    NxCecRspFile rsp{};
    return sendCmd(NxCecIpcCmd_TvOff, rsp, 100);
}

inline Result consoleSleep() {
    NxCecRspFile rsp{};
    return sendCmd(NxCecIpcCmd_ConsoleSleep, rsp, 100);
}

inline Result tvWake() {
    NxCecRspFile rsp{};
    return sendCmd(NxCecIpcCmd_TvWake, rsp, 100);
}

inline Result volumeUp() {
    return sendCmdFire(NxCecIpcCmd_VolumeUp);
}

inline Result volumeDown() {
    return sendCmdFire(NxCecIpcCmd_VolumeDown);
}

inline Result mute() {
    return sendCmdFire(NxCecIpcCmd_Mute);
}

} // namespace nxcec
