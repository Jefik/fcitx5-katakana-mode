#include "katakana.h"

#include <fcitx-config/iniparser.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/event.h>
#include <fcitx/instance.h>
#include <fcitx/text.h>
#include <notifications_public.h>

#include <memory>
#include <vector>

namespace {

using namespace katakanamode;

constexpr char configFile[] = "conf/katakanamode.conf";

// Converts every segment, keeping its format and the cursor position.
fcitx::Text convertText(const fcitx::Text &orig, KanaMode mode) {
    fcitx::Text result;
    const int cursor = orig.cursor();
    int newCursor = -1;
    size_t offset = 0;
    size_t newOffset = 0;
    bool afterKana = false;
    for (size_t i = 0; i < orig.size(); i++) {
        const auto &segment = orig.stringAt(i);
        if (cursor >= 0 && newCursor < 0 &&
            static_cast<size_t>(cursor) <= offset + segment.size()) {
            bool state = afterKana;
            newCursor = newOffset +
                        convert(segment.substr(0, cursor - offset), mode, state)
                            .size();
        }
        auto converted = convert(segment, mode, afterKana);
        offset += segment.size();
        newOffset += converted.size();
        result.append(std::move(converted), orig.formatAt(i));
    }
    result.setCursor(newCursor);
    return result;
}

class KatakanaMode : public fcitx::AddonInstance {
public:
    explicit KatakanaMode(fcitx::Instance *instance) : instance_(instance) {
        reloadConfig();
        // Before the input method, so it sees the new state while handling the
        // key.
        handlers_.emplace_back(instance->watchEvent(
            fcitx::EventType::InputContextKeyEvent,
            fcitx::EventWatcherPhase::PreInputMethod,
            [this](fcitx::Event &event) {
                keyEvent(static_cast<fcitx::KeyEvent &>(event));
            }));
        for (auto type : {fcitx::EventType::InputContextFocusOut,
                          fcitx::EventType::InputContextSwitchInputMethod}) {
            handlers_.emplace_back(instance->watchEvent(
                type, fcitx::EventWatcherPhase::PreInputMethod,
                [this](fcitx::Event &) { keep_.reset(); }));
        }
        commitFilter_ = instance->connect<fcitx::Instance::CommitFilter>(
            [this](fcitx::InputContext *, std::string &text) {
                text = commit(text, config_, keep_);
            });
        outputFilter_ = instance->connect<fcitx::Instance::OutputFilter>(
            [this](fcitx::InputContext *, fcitx::Text &text) {
                if (!keep_.pending()) {
                    text = convertText(text, *config_.mode);
                }
            });
    }

    void reloadConfig() override { fcitx::readAsIni(config_, configFile); }

    const fcitx::Configuration *getConfig() const override { return &config_; }

    void setConfig(const fcitx::RawConfig &raw) override {
        config_.load(raw, true);
        fcitx::safeSaveAsIni(config_, configFile);
    }

private:
    FCITX_ADDON_DEPENDENCY_LOADER(notifications, instance_->addonManager());

    void keyEvent(fcitx::KeyEvent &event) {
        if (event.isRelease() || !keyPress(event.rawKey(), config_, keep_)) {
            return;
        }
        fcitx::safeSaveAsIni(config_, configFile);
        if (notifications()) {
            notifications()->call<fcitx::INotifications::showTip>(
                "katakanamode-mode", "Katakana Mode", "fcitx",
                modeName(*config_.mode), "", 1500);
        }
        event.filterAndAccept();
    }

    fcitx::Instance *instance_;
    Config config_;
    KeepHiragana keep_;
    std::vector<std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>>
        handlers_;
    fcitx::ScopedConnection commitFilter_;
    fcitx::ScopedConnection outputFilter_;
};

class KatakanaModeFactory : public fcitx::AddonFactory {
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        return new KatakanaMode(manager->instance());
    }
};

} // namespace

FCITX_ADDON_FACTORY_V2(katakanamode, KatakanaModeFactory);
