
#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>

namespace ZepyroRecorder {

    struct RenderSettings {
        int width = 1920;
        int height = 1080;
        int64_t fps = 60;
        int64_t bitrate = 20000000;
        bool recordAudio = true;
        bool lossless = false;
    };

    class RecorderState {
    private:
        bool m_recording = false;
        bool m_rendering = false;
        RenderSettings m_settings;

    public:
        void startRecording() {
            m_recording = true;
        }

        void stopRecording() {
            m_recording = false;
        }

        void startRendering() {
            m_rendering = true;
        }

        void stopRendering() {
            m_rendering = false;
        }

        bool isRecording() const {
            return m_recording;
        }

        bool isRendering() const {
            return m_rendering;
        }

        RenderSettings& settings() {
            return m_settings;
        }
    };

    static RecorderState g_recorder;

}
