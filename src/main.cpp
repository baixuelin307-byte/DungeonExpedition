#include <cstdlib>
#include <cstring>
#include <memory>

#include "Game.h"
#ifdef DUNGEON_GUI
#include "Gui.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#endif

int main(int argc, char** argv) {
    bool autoPlay = false;
    bool console = false;
    int startRoom = 0;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--auto") == 0) autoPlay = true;
        else if (std::strcmp(argv[i], "--console") == 0) console = true;
        else if (std::strcmp(argv[i], "--room") == 0 && i + 1 < argc) startRoom = std::atoi(argv[++i]) - 1;
        else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) seedRng(static_cast<unsigned>(std::atoi(argv[++i])));
    }

    std::unique_ptr<Input> input;
#ifdef DUNGEON_GUI
    const bool gui = !autoPlay && !console;
#else
    const bool gui = false;
    (void)console;
#endif
    if (autoPlay) input = std::make_unique<AutoInput>();
    else if (!gui) input = std::make_unique<ConsoleInput>();
#ifdef DUNGEON_GUI
    else {
        try {
            input = std::make_unique<GuiInput>();
        } catch (const std::exception& e) {
            ui::print(std::string("Cannot open the window: ") + e.what());
            return 1;
        }
#ifdef _WIN32
        FreeConsole();
#endif
    }
#endif

    try {
        Game game(*input);
        game.setStartRoom(startRoom < 0 ? 0 : startRoom);
        game.run();
    } catch (const std::exception& e) {
        ui::print(std::string("Game ended: ") + e.what());
    }
    return 0;
}
