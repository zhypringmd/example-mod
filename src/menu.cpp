

#include <Geode/Geode.hpp>
#include <string>

using namespace geode::prelude;

void zepyroShowMenu() {
    std::string message =
        "ZepyroGDHack\n\n"
        "01. Player Hacks\n"
        "02. Physics and Performance\n"
        "03. Practice Tools\n"
        "04. Hitbox Tools\n"
        "05. Botting and Replay\n"
        "06. Internal Recorder and Renderer\n"
        "07. Cosmetics and Visuals\n"
        "08. Level Tools\n"
        "09. HUD and Statistics\n"
        "10. Interface and Quality of Life\n"
        "11. Creator Tools\n"
        "12. Audio Tools\n"
        "13. Developer Tools\n"
        "14. Multiplayer and Community\n"
        "15. Accessibility\n"
        "16. Advanced Player Tools\n"
        "17. Advanced Replay Tools\n"
        "18. Advanced Level Analysis\n"
        "19. Advanced Visual Tools\n"
        "20. Automation\n"
        "21. Advanced Statistics\n\n"
        "Configure available options in the "
        "Geode mod settings.\n\n"
        "More features are being implemented.";

    FLAlertLayer::create(
        "ZepyroGDHack",
        message,
        "Close"
    )->show();
}
