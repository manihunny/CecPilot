#include "log.h"
#include "nxcec_ipc.h"

#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <switch.h>

static Mutex g_logMutex;
static bool g_logReady = false;

static void ensureDir(void) {
    mkdir("sdmc:/config", 0777);
    mkdir(NXCEC_SD_DIR, 0777);
    mkdir("/config", 0777);
    mkdir("/config/nx-cec", 0777);
}

void cecLogInit(void) {
    mutexInit(&g_logMutex);
    ensureDir();
    g_logReady = true;
    cecLog("CecPilot: log init");
}

void cecLog(const char *fmt, ...) {
    if (!g_logReady) {
        return;
    }

    mutexLock(&g_logMutex);
    ensureDir();

    FILE *f = fopen(NXCEC_LOG_PATH, "a");
    if (!f) {
        f = fopen("/config/nx-cec/log.txt", "a");
    }
    if (f) {
        va_list args;
        va_start(args, fmt);
        vfprintf(f, fmt, args);
        va_end(args);
        fputc('\n', f);
        fflush(f);
        fclose(f);
    }

    mutexUnlock(&g_logMutex);
}
