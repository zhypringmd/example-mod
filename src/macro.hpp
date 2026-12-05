#pragma once

// ZGDM: ZepyroGDHack's macro format (plain text, one input per line).
//
//   ZGDM 1
//   level <level id>
//   name <level name>
//   inputs <count>
//   <tick> <button> <down> <player>
//
// tick   = physics tick since the start of the attempt
// button = 1 jump, 2 left, 3 right
// down   = 1 press, 0 release
// player = 1 or 2

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace zgd {

struct MacroInput {
    uint32_t tick = 0;
    int button = 1;
    bool down = false;
    bool player1 = true;
};

struct Macro {
    int levelID = 0;
    std::string levelName;
    std::vector<MacroInput> inputs;

    // Index of the first input at or after `tick`
    size_t firstAt(uint32_t tick) const {
        auto it = std::lower_bound(
            inputs.begin(), inputs.end(), tick,
            [](MacroInput const& input, uint32_t value) { return input.tick < value; }
        );
        return static_cast<size_t>(it - inputs.begin());
    }

    // Removes everything from `tick` onwards (used when respawning at a
    // checkpoint), then releases any button that would be left held down
    void rewindTo(uint32_t tick) {
        inputs.resize(this->firstAt(tick));

        bool held[2][4] = {};
        for (auto const& input : inputs)
            held[input.player1 ? 0 : 1][input.button] = input.down;

        for (int player = 0; player < 2; player++) {
            for (int button = 1; button <= 3; button++) {
                if (held[player][button])
                    inputs.push_back({tick, button, false, player == 0});
            }
        }
    }

    std::string serialize() const {
        std::string safeName = levelName;
        std::replace(safeName.begin(), safeName.end(), '\n', ' ');
        std::replace(safeName.begin(), safeName.end(), '\r', ' ');

        std::ostringstream out;
        out << "ZGDM 1\n"
            << "level " << levelID << '\n'
            << "name " << safeName << '\n'
            << "inputs " << inputs.size() << '\n';

        for (auto const& input : inputs) {
            out << input.tick << ' ' << input.button << ' '
                << (input.down ? 1 : 0) << ' ' << (input.player1 ? 1 : 2) << '\n';
        }

        return out.str();
    }

    // Returns false if the text is not a complete, valid ZGDM macro
    static bool parse(std::string_view text, Macro& out) {
        std::istringstream in{std::string(text)};
        std::string word;
        int version = 0;
        size_t count = 0;
        Macro macro;

        if (!(in >> word >> version) || word != "ZGDM" || version != 1) return false;
        if (!(in >> word >> macro.levelID) || word != "level") return false;
        if (!(in >> word) || word != "name") return false;
        std::getline(in, macro.levelName);
        if (!macro.levelName.empty() && macro.levelName.back() == '\r') macro.levelName.pop_back();
        if (!macro.levelName.empty() && macro.levelName.front() == ' ') macro.levelName.erase(0, 1);
        if (!(in >> word >> count) || word != "inputs" || count > 2'000'000) return false;

        uint32_t previous = 0;
        for (size_t i = 0; i < count; i++) {
            MacroInput input;
            int down = 0;
            int player = 0;

            if (!(in >> input.tick >> input.button >> down >> player)) return false;
            if (input.button < 1 || input.button > 3) return false;
            if (down < 0 || down > 1 || player < 1 || player > 2) return false;
            if (input.tick < previous) return false;

            input.down = down == 1;
            input.player1 = player == 1;
            previous = input.tick;
            macro.inputs.push_back(input);
        }

        out = std::move(macro);
        return true;
    }
};

} // namespace zgd
