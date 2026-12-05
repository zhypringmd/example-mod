#pragma once

#include <string>
#include <vector>

// Macro bot (replay.cpp)
namespace zgd::bot {
    enum class Mode { Idle, Recording, Playing };

    Mode mode();
    bool waiting();                  // armed, starts on the next attempt
    std::string status();

    void record();
    void recordSuccessOnly();        // saved only if the level is completed
    void play();                     // plays the selected macro
    void stop();                     // saves if recording

    std::vector<std::string> list(); // saved macro file names
    std::string selected();
    void cycle(int direction);
}

// Video recorder (recorder.cpp)
namespace zgd::video {
    bool active();
    std::string status();

    void start();
    void stop();

    // Called by the game hooks
    void levelCompleted();
    void levelClosed();
}

namespace zgd {
    // Restarts the current level from 0% if one is paused. Returns false when
    // no level is open.
    bool restartLevel();
}
