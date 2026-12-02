#pragma once
#include "Context.h"

enum class RoomResult { Cleared, Defeated };

class Room {
public:
    virtual ~Room() = default;
    virtual std::string title() const = 0;
    virtual RoomResult enter(GameContext& ctx) = 0;
};

class BattleRoom : public Room {
public:
    explicit BattleRoom(std::vector<std::string> enemyIds, bool boss = false)
        : enemyIds_(std::move(enemyIds)), boss_(boss) {}
    std::string title() const override { return boss_ ? "Boss Room" : "Battle Room"; }
    RoomResult enter(GameContext& ctx) override;

private:
    std::vector<std::string> enemyIds_;
    bool boss_;
};

class TreasureRoom : public Room {
public:
    TreasureRoom(std::string gearName, int attack, int defense, int hp)
        : gearName_(std::move(gearName)), attack_(attack), defense_(defense), hp_(hp) {}
    std::string title() const override { return "Treasure Room"; }
    RoomResult enter(GameContext& ctx) override;

private:
    std::string gearName_;
    int attack_, defense_, hp_;
};

class RestRoom : public Room {
public:
    std::string title() const override { return "Rest Room"; }
    RoomResult enter(GameContext& ctx) override;
};

class Dungeon {
public:
    static Dungeon standard();
    std::size_t size() const { return rooms_.size(); }
    Room& room(std::size_t i) { return *rooms_[i]; }
    void add(std::unique_ptr<Room> room) { rooms_.push_back(std::move(room)); }

private:
    std::vector<std::unique_ptr<Room>> rooms_;
};
