
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>

// The header location differs between versions of the FFmpeg API mod
#if __has_include(<eclipse.ffmpeg-api/include/events.hpp>)
    #include <eclipse.ffmpeg-api/include/events.hpp>
#else
    #include <eclipse.ffmpeg-api/events.hpp>
#endif

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using namespace geode::prelude;

// Renders the level offscreen at the chosen size and sends every frame to
// FFmpeg. The game is stepped by exactly 1/FPS per frame, so the video plays
// at normal speed however fast or slow rendering is. Video only, no audio.
//
// For speed, encoding runs on its own thread, and while a macro is playing
// many frames are rendered for each screen refresh.
namespace {
    struct Capture {
        std::unique_ptr<ffmpeg::events::Recorder> encoder;
        std::string fileName;
        std::string codec;

        // Frames travel from the game thread to the encoder thread. Only a few
        // buffers exist, so memory stays bounded even at 4K.
        std::thread worker;
        std::mutex mutex;
        std::condition_variable changed;
        std::deque<std::vector<uint8_t>> queued;
        std::deque<std::vector<uint8_t>> spare;
        bool finished = false;
        bool failed = false;
        std::string error;
        std::chrono::steady_clock::time_point started;
        GLuint texture = 0;
        GLuint framebuffer = 0;
        int width = 0;
        int height = 0;
        int fps = 60;
        int frames = 0;
        int framesAfterEnd = -1; // counts down after level completion

        // Only reached while still running if the game is shutting down
        ~Capture() {
            if (worker.joinable()) worker.detach();
        }
    };

    std::unique_ptr<Capture> s_capture;
    bool s_waiting = false; // armed, opens the file on the first frame

    void notify(std::string const& text, NotificationIcon icon = NotificationIcon::Info) {
        Notification::create(text, icon)->show();
    }

    // Tries the wanted codecs in order and keeps the first one that opens
    bool tryCodecs(
        Capture& capture, ffmpeg::RenderSettings settings,
        std::vector<char const*> const& wanted, std::vector<std::string> const& codecs
    ) {
        for (auto name : wanted) {
            if (std::find(codecs.begin(), codecs.end(), name) == codecs.end()) continue;

            auto encoder = std::make_unique<ffmpeg::events::Recorder>();
            if (!encoder->isValid()) return false;

            settings.m_codec = name;
            auto result = encoder->init(settings);
            if (result.isOk()) {
                capture.encoder = std::move(encoder);
                capture.codec = name;
                capture.fileName = settings.m_outputFile.filename().string();
                return true;
            }
            log::warn("Encoder {} failed: {}", name, result.unwrapErr());
        }
        return false;
    }

    // Opens the first encoder that works. Hardware encoders are much faster,
    // but can be listed on devices without the hardware, so each one is tried.
    bool openEncoder(Capture& capture, ffmpeg::RenderSettings settings) {
        auto codecs = ffmpeg::events::Recorder::getAvailableCodecs();

        // "Lossless Replay Rendering": no compression loss. The files are very
        // large and use .mkv, because .mp4 cannot hold these codecs.
        if (Mod::get()->getSettingValue<bool>("lossless-render")) {
            auto lossless = settings;
            lossless.m_outputFile.replace_extension(".mkv");
            if (tryCodecs(capture, lossless, {"ffv1", "utvideo", "huffyuv"}, codecs)) return true;

            Notification::create(
                "No lossless encoder in FFmpeg API, rendering at the highest quality instead",
                NotificationIcon::Warning
            )->show();
        }

        return tryCodecs(
            capture, settings,
            {"h264_nvenc", "h264_amf", "h264_mediacodec", "libx264", "h264_mf", "mpeg4"},
            codecs
        );
    }

    // Encoder thread: no game or cocos calls allowed here
    void encodeLoop(Capture* capture) {
        std::unique_lock lock(capture->mutex);

        while (true) {
            capture->changed.wait(lock, [capture] {
                return capture->finished || !capture->queued.empty();
            });
            if (capture->queued.empty()) return; // finished and drained

            auto frame = std::move(capture->queued.front());
            capture->queued.pop_front();

            lock.unlock();
            auto result = capture->encoder->writeFrame(frame);
            lock.lock();

            if (result.isErr() && !capture->failed) {
                capture->failed = true;
                capture->error = result.unwrapErr();
            }
            capture->spare.push_back(std::move(frame));
            capture->changed.notify_all();
        }
    }

    void release(Capture& capture) {
        if (capture.framebuffer) glDeleteFramebuffers(1, &capture.framebuffer);
        if (capture.texture) glDeleteTextures(1, &capture.texture);
    }

    bool open() {
        auto winSize = CCDirector::get()->getWinSize();
        auto capture = std::make_unique<Capture>();

        capture->height = static_cast<int>(Mod::get()->getSavedValue<int64_t>("video-height", 2160));
        capture->width = static_cast<int>(capture->height * winSize.width / winSize.height) / 2 * 2;
        capture->fps = static_cast<int>(Mod::get()->getSavedValue<int64_t>("video-fps", 60));
        auto mbps = Mod::get()->getSavedValue<int64_t>("video-mbps", 100);

        auto dir = Mod::get()->getSaveDir() / "renders";
        (void) file::createDirectoryAll(dir);
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
        capture->fileName = fmt::format("zgd_{}.mp4", seconds);

        ffmpeg::RenderSettings settings;
        settings.m_pixelFormat = ffmpeg::PixelFormat::RGBA;
        settings.m_bitrate = mbps * 1'000'000;
        settings.m_width = capture->width;
        settings.m_height = capture->height;
        settings.m_fps = static_cast<uint16_t>(capture->fps);
        settings.m_doVerticalFlip = true; // OpenGL images are upside down
        settings.m_outputFile = dir / capture->fileName;

        if (!openEncoder(*capture, settings)) {
            notify("Could not start an encoder. Check FFmpeg API or lower the quality.", NotificationIcon::Error);
            return false;
        }

        for (int i = 0; i < 3; i++) {
            capture->spare.emplace_back(static_cast<size_t>(capture->width) * capture->height * 4);
        }

        GLint oldFramebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFramebuffer);

        glGenTextures(1, &capture->texture);
        ccGLBindTexture2D(capture->texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, capture->width, capture->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glGenFramebuffers(1, &capture->framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, capture->framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, capture->texture, 0);
        bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, oldFramebuffer);

        if (!complete) {
            capture->encoder->stop();
            release(*capture);
            notify("This device can't render at that resolution", NotificationIcon::Error);
            return false;
        }

        capture->started = std::chrono::steady_clock::now();
        capture->worker = std::thread(encodeLoop, capture.get());
        log::info("Rendering with {}", capture->codec);

        s_capture = std::move(capture);
        return true;
    }

    void captureFrame(PlayLayer* layer) {
        auto& capture = *s_capture;

        // Wait for a free buffer if the encoder is behind
        std::vector<uint8_t> pixels;
        std::string error;
        {
            std::unique_lock lock(capture.mutex);
            capture.changed.wait(lock, [&capture] {
                return capture.failed || !capture.spare.empty();
            });
            if (capture.failed) {
                error = capture.error;
            }
            else {
                pixels = std::move(capture.spare.front());
                capture.spare.pop_front();
            }
        }
        if (pixels.empty()) {
            log::error("Recorder frame failed: {}", error);
            notify("Recording failed while encoding", NotificationIcon::Error);
            zgd::video::stop();
            return;
        }

        GLint oldFramebuffer = 0;
        GLint viewport[4] = {};
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFramebuffer);
        glGetIntegerv(GL_VIEWPORT, viewport);

        glBindFramebuffer(GL_FRAMEBUFFER, capture.framebuffer);
        glViewport(0, 0, capture.width, capture.height);
        glClear(GL_COLOR_BUFFER_BIT);
        layer->visit();
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, capture.width, capture.height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

        glBindFramebuffer(GL_FRAMEBUFFER, oldFramebuffer);
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);

        {
            std::lock_guard lock(capture.mutex);
            capture.queued.push_back(std::move(pixels));
        }
        capture.changed.notify_all();
        capture.frames++;
    }
}

namespace zgd::video {
    bool active() { return s_waiting || s_capture != nullptr; }

    std::string status() {
        if (s_waiting) return "Waiting: play a level";
        if (!s_capture) return "Not recording";
        std::chrono::duration<float> elapsed = std::chrono::steady_clock::now() - s_capture->started;
        return fmt::format("{:.1f}s of video, {:.0f} frames/s ({})",
            static_cast<float>(s_capture->frames) / s_capture->fps,
            s_capture->frames / std::max(elapsed.count(), .001f),
            s_capture->codec);
    }

    void start() {
        if (active()) return;
        s_waiting = true;
        notify(PlayLayer::get() ? "Recording starts when you resume" : "Open a level to start recording");
    }

    void stop() {
        s_waiting = false;
        if (!s_capture) return;

        // Let the encoder thread finish the queued frames first
        {
            std::lock_guard lock(s_capture->mutex);
            s_capture->finished = true;
        }
        s_capture->changed.notify_all();
        s_capture->worker.join();

        s_capture->encoder->stop();
        release(*s_capture);

        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - s_capture->started
        ).count();
        if (s_capture->failed) {
            notify("The video may be incomplete: encoding failed", NotificationIcon::Error);
        }
        else {
            notify(fmt::format("Saved renders/{} in {}m {}s", s_capture->fileName, seconds / 60, seconds % 60),
                NotificationIcon::Success);
        }
        s_capture.reset();
    }

    void levelCompleted() {
        // Keep the first 3 seconds of the end screen
        if (s_capture) s_capture->framesAfterEnd = s_capture->fps * 3;
    }

    void levelClosed() {
        if (s_capture) stop();
    }
}

class $modify(ZgdScheduler, CCScheduler) {
    void update(float dt) {
        auto layer = PlayLayer::get();
        bool running = layer && !layer->m_isPaused;

        if (running && s_waiting) {
            s_waiting = false;
            open();
        }

        if (!running || !s_capture) {
            if (running && zgd::bot::mode() == zgd::bot::Mode::Playing && !zgd::bot::waiting() &&
                Mod::get()->getSettingValue<bool>("slow-motion-replay")) {
                dt *= .5f;
            }
            CCScheduler::update(dt);
            return;
        }

        // Render as many frames as fit in 100 ms before letting the screen
        // redraw. Only when nobody has to play: a macro, or the end screen.
        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);

        do {
            bool automatic = s_capture->framesAfterEnd > 0 ||
                (zgd::bot::mode() == zgd::bot::Mode::Playing && !zgd::bot::waiting());

            CCScheduler::update(1.f / s_capture->fps);

            // The update may have closed the level or stopped the recorder
            if (!s_capture || PlayLayer::get() != layer) return;
            captureFrame(layer);
            if (!s_capture) return;

            if (s_capture->framesAfterEnd > 0 && --s_capture->framesAfterEnd == 0) {
                zgd::video::stop();
                return;
            }
            if (!automatic) return;
        } while (!layer->m_isPaused && std::chrono::steady_clock::now() < deadline);
    }
};
