#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include "nxcec_client.hpp"
#include "nxcec_exit.hpp"
#include "nxcec_i18n.hpp"

#include <cstdio>
#include <string>

namespace {

using nxcec::i18n::tr;

char g_statusLine[160] = "...";

void refreshStatus() {
    NxCecStatus st{};
    Result rc = nxcec::getStatus(st);
    if (R_FAILED(rc) || st.api_version == 0) {
        std::snprintf(
            g_statusLine,
            sizeof(g_statusLine),
            "%s: %s",
            tr("Status", "Статус"),
            tr("sysmodule offline", "модуль не запущен - проверь карту / перезагрузку")
        );
        return;
    }
    std::snprintf(
        g_statusLine,
        sizeof(g_statusLine),
        "%s: %s",
        tr("Status", "Статус"),
        tr("ready", "готово")
    );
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
        /* Subtitle = short description + version (not a list "button"). */
        const std::string subtitle =
            std::string(tr("HDMI-CEC TV remote", "Пульт ТВ по HDMI-CEC")) + "  ·  v1.0";
        auto *frame = new tsl::elm::OverlayFrame("CecPilot", subtitle);
        auto *list = new tsl::elm::List();

        refreshStatus();
        list->addItem(
            new tsl::elm::CustomDrawer([](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32 h) {
                renderer->drawString(
                    g_statusLine,
                    false,
                    x + 5,
                    y + 22,
                    18,
                    a(tsl::style::color::ColorDescription)
                );
            }),
            36
        );

        list->addItem(new tsl::elm::CategoryHeader(tr("Power", "Питание")));

        auto *standby = new tsl::elm::ListItem(tr("TV Off + Sleep", "Телевизор и консоль"));
        standby->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                return requestSleepCmd(nxcec::tvStandby);
            }
            return false;
        });
        list->addItem(standby);

        auto *tvOff = new tsl::elm::ListItem(tr("TV Off", "Только телевизор"));
        tvOff->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runCmd(nxcec::tvOff);
            }
            return false;
        });
        list->addItem(tvOff);

        auto *cSleep = new tsl::elm::ListItem(tr("Console Sleep", "Только консоль"));
        cSleep->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                return requestSleepCmd(nxcec::consoleSleep);
            }
            return false;
        });
        list->addItem(cSleep);

        auto *wake = new tsl::elm::ListItem(tr("TV Wake", "Включить телевизор"));
        wake->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runCmd(nxcec::tvWake);
            }
            return false;
        });
        list->addItem(wake);

        list->addItem(new tsl::elm::CategoryHeader(tr("Volume", "Громкость")));
        list->addItem(
            new tsl::elm::CustomDrawer([](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32 h) {
                renderer->drawString(
                    tr("Also L/R, D-Pad and stick (hold)", "Также L/R, ←/→ и стик (удержание)"),
                    false,
                    x + 13,
                    y + 18,
                    15,
                    a(tsl::style::color::ColorDescription)
                );
            }),
            28
        );

        auto *volUp = new tsl::elm::ListItem(tr("Vol +", "Громче"));
        volUp->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::volumeUp);
            }
            return false;
        });
        list->addItem(volUp);

        auto *volDown = new tsl::elm::ListItem(tr("Vol -", "Тише"));
        volDown->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::volumeDown);
            }
            return false;
        });
        list->addItem(volDown);

        auto *mute = new tsl::elm::ListItem(tr("Mute", "Без звука"));
        mute->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                return runVol(nxcec::mute);
            }
            return false;
        });
        list->addItem(mute);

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

    bool m_hidePending = false;
};

class CecOverlay : public tsl::Overlay {
public:
    void initServices() override {
        fsdevMountSdmc();
        setInitialize();
        nxcec::i18n::init();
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
