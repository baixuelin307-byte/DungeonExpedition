#include "Room.h"

#include "BattleManager.h"

RoomResult BattleRoom::enter(GameContext& ctx) {
    std::vector<std::unique_ptr<Enemy>> enemies;
    for (const auto& id : enemyIds_) enemies.push_back(makeEnemy(id));

    ui::print(boss_ ? "A huge shadow rises in front of you..." : "Enemies attack!");
    for (const auto& e : enemies) ui::print("  - " + e->name());

    BattleManager battle(ctx);
    if (!battle.run(enemies)) return RoomResult::Defeated;

    ui::line();
    ui::print("Victory!");
    ctx.party.reviveFallen(25);
    if (!boss_ && randInt(0, 1) == 0) {
        ctx.inventory.items.push_back(std::make_unique<HealthPotion>());
        ui::print("The enemies dropped a Health Potion.");
    }
    return RoomResult::Cleared;
}

RoomResult TreasureRoom::enter(GameContext& ctx) {
    ui::print("You open the chest and find:");
    ctx.inventory.gear.push_back(std::make_unique<Equipment>(gearName_, attack_, defense_, hp_));
    ui::print("  - " + ctx.inventory.gear.back()->describe());
    ctx.inventory.items.push_back(std::make_unique<HealthPotion>());
    ctx.inventory.items.push_back(std::make_unique<ManaPotion>());
    ui::print("  - Health Potion");
    ui::print("  - Mana Potion");
    return RoomResult::Cleared;
}

RoomResult RestRoom::enter(GameContext& ctx) {
    ui::print("A quiet campfire. The whole party rests and recovers fully.");
    ctx.party.restAll();
    return RoomResult::Cleared;
}

Dungeon Dungeon::standard() {
    Dungeon d;
    d.add(std::make_unique<BattleRoom>(std::vector<std::string>{"Goblin", "Goblin"}));
    d.add(std::make_unique<TreasureRoom>("Iron Sword", 4, 0, 0));
    d.add(std::make_unique<BattleRoom>(std::vector<std::string>{"Skeleton", "Goblin"}));
    d.add(std::make_unique<RestRoom>());
    d.add(std::make_unique<BattleRoom>(std::vector<std::string>{"DarkPriest", "Skeleton"}));
    d.add(std::make_unique<TreasureRoom>("Knight Armor", 0, 4, 20));
    d.add(std::make_unique<RestRoom>());
    d.add(std::make_unique<BattleRoom>(std::vector<std::string>{"Dragon"}, true));
    return d;
}
