#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NXCEC_IPC_SERVICE_NAME "nxcec"
#define NXCEC_IPC_API_VERSION  1

#define NXCEC_SD_DIR      "sdmc:/config/nx-cec"
#define NXCEC_CMD_PATH    "sdmc:/config/nx-cec/cmd.bin"
#define NXCEC_RSP_PATH    "sdmc:/config/nx-cec/rsp.bin"
#define NXCEC_LOG_PATH    "sdmc:/config/nx-cec/log.txt"

enum NxCecIpcCmd {
    NxCecIpcCmd_GetApiVersion = 0,
    NxCecIpcCmd_GetStatus     = 1,
    NxCecIpcCmd_TvStandby     = 2,
    NxCecIpcCmd_VolumeUp      = 3,
    NxCecIpcCmd_VolumeDown    = 4,
    NxCecIpcCmd_Mute          = 5,
    NxCecIpcCmd_TvWake        = 10,
    NxCecIpcCmd_TvOff         = 14,
    NxCecIpcCmd_ConsoleSleep  = 15,
};

enum NxCecBackend {
    NxCecBackend_None   = 0,
    NxCecBackend_CecMgr = 1,
};

#pragma pack(push, 1)
typedef struct {
    uint32_t api_version;
    uint32_t backend;
    uint32_t last_result;
    uint32_t flags;
    char     detail[96];
    uint8_t  reserved[4];
} NxCecStatus;

typedef struct {
    uint32_t magic;
    uint32_t cmd;
    uint32_t seq;
    uint32_t reserved;
    uint8_t  pad[64];
} NxCecCmdFile;

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint32_t result;
    NxCecStatus status;
} NxCecRspFile;
#pragma pack(pop)

enum NxCecStatusFlags {
    NxCecStatusFlag_CecMgrOk = 1u << 0,
};

#define NXCEC_CMD_MAGIC 0x434D4443u /* CMDC */
#define NXCEC_RSP_MAGIC 0x52535043u /* RSPC */

#ifdef __cplusplus
}
#endif
