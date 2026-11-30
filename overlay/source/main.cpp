#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include "nxcec_client.hpp"
#include "nxcec_exit.hpp"

#include <cstdio>

namespace {

char g_statusLine[160] = "...";

void refreshStatus() {
    NxCecStatus st{};
    Result rc = nxcec::getStatus(st);
    if (R_FAILED(rc) || st.api_version == 0) {
        std::snprintf(
            g_statusLine,
            sizeof(g_statusLine),
            "%s",
            "sysmodule offline - check SD / reboot"
        );
        return;
    }
    std::snprintf(g_statusLine, sizeof(g_statusLine), "%s", "ready");
}

bool runCmd(Result (*fn)()) {
    if (!nxcec::isAlive()) {
        refreshStatus();
        return true;
    }
    (void)fn();
    refreshStatus();
    return true;
}

bool runVol(Result (*fn)()) {
    if (!nxcec::isAlive()) {
        return true;
    }
    (void)fn();
    return true;
}

/* L / Left / stick left = quieter; R / Right / stick right = louder. */
bool handleVolumeKeys(u64 keysDown, u64 keysHeld, HidAnalogStickState left) {
    constexpr s32 kDead = 16000;
    constexpr u32 kHoldStart = 10;
    constexpr u32 kHoldEvery = 3;
    static u32 hold = 0;

    const bool louder =
        (keysHeld & (HidNpadButton_R | HidNpadButton_Right)) != 0 || left.x > kDead;
    const bool quieter =
        (keysHeld & (HidNpadButton_L | HidNpadButton_Left)) != 0 || left.x < -kDead;

    if (keysDown & (HidNpadButton_R | HidNpadButton_Right)) {
        hold = 0;
        return runVol(nxcec::volumeUp);
    }
    if (keysDown & (HidNpadButton_L | HidNpadButton_Left)) {
        hold = 0;
        return runVol(nxcec::volumeDown);
    }

    if (louder != quieter) {
        hold++;
        if (hold == 1 || (hold >= kHoldStart && ((hold - kHoldStart) % kHoldEvery) == 0)) {
            return runVol(louder ? nxcec::volumeUp : nxcec::volumeDown);
        }
        return true;
    }
    hold = 0;
    return false;
}

} // namespace

class CecGui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        auto *frame = new tsl::elm::OverlayFrame("CecPilot", "v1.0.0");
        auto *list = new tsl::elm::List();

        refreshStatus();
        m_statusItem = new tsl::elm::ListItem(g_statusLine);
        list->addItem(m_statusItem);

        list->addItem(new tsl::elm::CategoryHeader("Power"));

        auto *standby = new tsl::elm::ListItem("TV Off + Sleep");
        standby->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                return requestSleepCmd(nxcec::tvStandby);
            }
            return false;
        });
        list->addItem(standby);

        auto *tvOff = new tsl::elm::ListItem("TV Off");
        tvOff->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runCmd(nxcec::tvOff);
            }
            return false;
        });
        list->addItem(tvOff);

        auto *cSleep = new tsl::elm::ListItem("Console Sleep");
        cSleep->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                return requestSleepCmd(nxcec::consoleSleep);
            }
            return false;
        });
        list->addItem(cSleep);

        auto *wake = new tsl::elm::ListItem("TV Wake");
        wake->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runCmd(nxcec::tvWake);
            }
            return false;
        });
        list->addItem(wake);

        list->addItem(new tsl::elm::CategoryHeader("Volume"));

        auto *volUp = new tsl::elm::ListItem("Vol +");
        volUp->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::volumeUp);
            }
            return false;
        });
        list->addItem(volUp);

        auto *volDown = new tsl::elm::ListItem("Vol -");
        volDown->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::volumeDown);
            }
            return false;
        });
        list->addItem(volDown);

        auto *mute = new tsl::elm::ListItem("Mute");
        mute->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::mute);
            }
            return false;
        });
        list->addItem(mute);

        list->addItem(new tsl::elm::ListItem("Also L/R, D-Pad and stick (hold)"));

        frame->setContent(list);
        return frame;
    }

    bool handleInput(
        u64 keysDown,
        u64 keysHeld,
        const HidTouchState &touch,
        HidAnalogStickState left,
        HidAnalogStickState right
    ) override {
        if (handleVolumeKeys(keysDown, keysHeld, left)) {
            return true;
        }
        return tsl::Gui::handleInput(keysDown, keysHeld, touch, left, right);
    }

    void update() override {
        if (m_statusItem) {
            m_statusItem->setText(g_statusLine);
        }
        if (m_hidePending) {
            m_hidePending = false;
            nxcec::hideOverlayLayer();
        }
    }

private:
    bool requestSleepCmd(Result (*fn)()) {
        if (!nxcec::isAlive()) {
            refreshStatus();
            return true;
        }
        (void)fn();
        m_hidePending = true;
        return true;
    }

    tsl::elm::ListItem *m_statusItem = nullptr;
    bool m_hidePending = false;
};

class CecOverlay : public tsl::Overlay {
public:
    void initServices() override {
        fsdevMountSdmc();
        setInitialize();
        setExit();
    }

    void exitServices() override {}

    std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<CecGui>();
    }
};

int main(int argc, char **argv) {
    return tsl::loop<CecOverlay>(argc, argv);
}
