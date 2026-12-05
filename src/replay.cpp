
#include <Geode/Geode.hpp>
#include <vector>
#include <cstdint>

namespace ZepyroReplay {

    struct ReplayEvent {
        uint64_t frame = 0;
        int button = 0;
        bool pressed = false;
        bool player1 = true;
    };

    class ReplayData {
    private:
        std::vector<ReplayEvent> m_events;
        bool m_recording = false;

    public:
        void start() {
            m_events.clear();
            m_recording = true;
        }

        void stop() {
            m_recording = false;
        }

        void addEvent(
            uint64_t frame,
            int button,
            bool pressed,
            bool player1
        ) {
            if (!m_recording)
                return;

            m_events.push_back({
                frame,
                button,
                pressed,
                player1
            });
        }

        void clear() {
            m_events.clear();
            m_recording = false;
        }

        bool isRecording() const {
            return m_recording;
        }

        size_t eventCount() const {
            return m_events.size();
        }

        const std::vector<ReplayEvent>& events() const {
            return m_events;
        }
    };

    static ReplayData g_replay;

}
