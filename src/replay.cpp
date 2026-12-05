#include "macro.hpp"
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <chrono>

using namespace geode::prelude;

namespace {
    using zgd::bot::Mode;

    Mode s_mode = Mode::Idle;
    bool s_waiting = false;   // armed, not started yet
    bool s_injecting = false; // the bot is pressing a button right now
    bool s_resetting = false;
    bool s_successOnly = false; // discard unless the level gets completed
    bool s_completed = false;
    uint32_t s_tick = 0;
    size_t s_index = 0;
    zgd::Macro s_macro;       // being recorded or played

    std::filesystem::path macroDir() {
        auto dir = Mod::get()->getSaveDir() / "macros";
        (void) file::createDirectoryAll(dir);
        return dir;
    }

    void notify(std::string const& text, NotificationIcon icon = NotificationIcon::Info) {
        Notification::create(text, icon)->show();
    }

    bool isCurrentPlayLayer(GJBaseGameLayer* layer) {
        auto playLayer = PlayLayer::get();
        return playLayer && static_cast<GJBaseGameLayer*>(playLayer) == layer;
    }

    void save() {
        if (s_macro.inputs.empty()) {
            notify("Nothing recorded, macro not saved");
            return;
        }

        std::string name;
        for (char c : s_macro.levelName) {
            bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
            name += safe ? c : '_';
        }
        if (name.empty()) name = "macro";

        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
        auto fileName = fmt::format("{}_{}.zgdm", name, seconds);

        if (file::writeString(macroDir() / fileName, s_macro.serialize()).isOk()) {
            Mod::get()->setSavedValue<std::string>("selected-macro", fileName);
            notify("Macro saved: " + fileName, NotificationIcon::Success);
        }
        else {
            notify("Could not save the macro", NotificationIcon::Error);
        }
    }

    // Starts an armed recording or playback at the beginning of an attempt
    void begin(PlayLayer* layer) {
        s_waiting = false;
        s_index = 0;

        if (s_mode == Mode::Recording) {
            s_macro = {};
            s_macro.levelID = layer->m_level->m_levelID.value();
            s_macro.levelName = layer->m_level->m_levelName;
        }
        else if (s_macro.levelID != layer->m_level->m_levelID.value()) {
            notify("Warning: this macro was made on another level", NotificationIcon::Warning);
        }
    }
}

namespace zgd {
    bool restartLevel() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!PlayLayer::get() || !scene) return false;

        if (auto pause = scene->getChildByType<PauseLayer>(0)) {
            pause->onRestartFull(nullptr);
        }
        else {
            PlayLayer::get()->resetLevelFromStart();
        }
        return true;
    }
}

namespace zgd::bot {
    Mode mode() { return s_mode; }
    bool waiting() { return s_waiting; }

    std::string status() {
        if (s_mode == Mode::Idle) return "Idle";
        if (s_waiting) return "Waiting: open a level";
        if (s_mode == Mode::Recording)
            return fmt::format("Recording ({} inputs)", s_macro.inputs.size());
        return fmt::format("Playing ({}/{})", s_index, s_macro.inputs.size());
    }

    std::vector<std::string> list() {
        std::vector<std::string> names;
        auto files = file::readDirectory(macroDir());
        if (files.isOk()) {
            for (auto const& path : files.unwrap()) {
                if (path.extension() == ".zgdm")
                    names.push_back(utils::string::pathToString(path.filename()));
            }
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    std::string selected() {
        auto names = list();
        if (names.empty()) return "";

        auto saved = Mod::get()->getSavedValue<std::string>("selected-macro", "");
        if (std::find(names.begin(), names.end(), saved) != names.end()) return saved;
        return names.back();
    }

    void cycle(int direction) {
        auto names = list();
        if (names.empty()) return;

        auto it = std::find(names.begin(), names.end(), selected());
        int count = static_cast<int>(names.size());
        int index = static_cast<int>(it - names.begin());
        index = ((index + direction) % count + count) % count;
        Mod::get()->setSavedValue<std::string>("selected-macro", names[index]);
    }

    void record() {
        stop();
        s_successOnly = false;
        s_completed = false;
        s_mode = Mode::Recording;
        s_waiting = true;
        if (!restartLevel()) notify("Open a level to start recording");
    }

    void recordSuccessOnly() {
        record();
        s_successOnly = true;
    }

    void play() {
        stop();

        auto name = selected();
        if (name.empty()) {
            notify("No macros yet. Record one first.", NotificationIcon::Warning);
            return;
        }

        auto text = file::readString(macroDir() / name);
        if (text.isErr() || !zgd::Macro::parse(text.unwrap(), s_macro)) {
            notify("That macro file is damaged", NotificationIcon::Error);
            return;
        }

        s_mode = Mode::Playing;
        s_waiting = true;
        if (!restartLevel()) notify("Open the level to play the macro");
    }

    void stop() {
        if (s_mode == Mode::Recording && !s_waiting && (!s_successOnly || s_completed)) save();
        s_mode = Mode::Idle;
        s_waiting = false;
    }
}

class $modify(ZgdBotGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (isCurrentPlayLayer(this)) {
            // Recording and playback both use the tick number seen here
            s_tick = m_gameState.m_currentProgress;

            if (s_mode == Mode::Playing && !s_waiting) {
                while (s_index < s_macro.inputs.size() && s_macro.inputs[s_index].tick <= s_tick) {
                    auto const& input = s_macro.inputs[s_index++];
                    s_injecting = true;
                    this->handleButton(input.down, input.button, input.player1);
                    s_injecting = false;
                }
            }
        }

        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        bool inLevel = isCurrentPlayLayer(this);

        // Ignore the real player's inputs while a macro is playing
        if (inLevel && s_mode == Mode::Playing && !s_waiting && !s_injecting) return;

        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (inLevel && s_mode == Mode::Recording && !s_waiting && !s_resetting &&
            button >= 1 && button <= 3) {
            // Keep ticks in order even if an input arrives between updates
            uint32_t tick = s_tick;
            if (!s_macro.inputs.empty()) tick = std::max(tick, s_macro.inputs.back().tick);
            s_macro.inputs.push_back({tick, button, down, isPlayer1});
        }
    }
};

class $modify(ZgdBotPlayLayer, PlayLayer) {
    void resetLevel() {
        s_resetting = true;
        PlayLayer::resetLevel();
        s_resetting = false;

        s_tick = m_gameState.m_currentProgress;

        if (s_waiting) {
            if (s_tick == 0) begin(this);
        }
        else if (s_mode == Mode::Recording) {
            s_macro.rewindTo(s_tick);
        }
        else if (s_mode == Mode::Playing) {
            s_index = s_macro.firstAt(s_tick);
        }
    }

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        s_tick = 0;
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (s_waiting) begin(this);
        return true;
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        s_completed = true;
        if (s_mode != Mode::Idle && !s_waiting) zgd::bot::stop();
    }

    void onQuit() {
        if (s_mode != Mode::Idle && !s_waiting) zgd::bot::stop();
        PlayLayer::onQuit();
    }
};
