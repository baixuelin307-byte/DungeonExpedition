#pragma once
#include "Context.h"
#include "Room.h"

class Game {
public:
    explicit Game(Input& input) : ctx_(input), dungeon_(Dungeon::standard()) {}
    void run();
    void setStartRoom(int room) { startRoom_ = room; }

private:
    void playDungeon();
    void newGame();
    bool mainMenu();
    bool betweenRooms();
    void manageEquipment();
    void useItemOutsideBattle();
    void autoEquip();

    GameContext ctx_;
    Dungeon dungeon_;
    int nextRoom_ = 0;
    int startRoom_ = 0;
};
