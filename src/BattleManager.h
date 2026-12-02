#pragma once
#include "Context.h"
#include "Enemy.h"
#include "Skill.h"

class BattleManager {
public:
    explicit BattleManager(GameContext& ctx) : ctx_(ctx) {}

    bool run(std::vector<std::unique_ptr<Enemy>>& enemies);

private:
    using Enemies = std::vector<std::unique_ptr<Enemy>>;

    static bool anyAlive(const Enemies& enemies);
    void printState(const Enemies& enemies) const;
    void heroTurn(Hero& hero, Enemies& enemies);
    Character* pickTarget(Hero& hero, TargetType type, Enemies& enemies);
    Character* pickFrom(const std::vector<Character*>& candidates);
    bool useItem();

    GameContext& ctx_;
};
