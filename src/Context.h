#pragma once
#include "Enemy.h"
#include "Input.h"
#include "Item.h"
#include "Party.h"

struct GameContext {
    explicit GameContext(Input& in) : input(in) {}
    Party party;
    Inventory inventory;
    Input& input;

    const std::vector<std::unique_ptr<Enemy>>* enemies = nullptr;
    const Character* active = nullptr;
    std::string roomTitle;
    int roomIndex = 0;
    int roomCount = 0;
    int round = 0;
    int generation = 0;
};
