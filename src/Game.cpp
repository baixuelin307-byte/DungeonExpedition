#include "Game.h"

#include <fstream>

void Game::newGame() {
    ctx_.party = Party();
    ctx_.inventory = Inventory();
    ctx_.party.add(std::make_unique<Warrior>());
    ctx_.party.add(std::make_unique<Mage>());
    ctx_.party.add(std::make_unique<Healer>());
    ctx_.inventory.items.push_back(std::make_unique<HealthPotion>());
    ctx_.inventory.items.push_back(std::make_unique<HealthPotion>());
    ctx_.inventory.items.push_back(std::make_unique<ManaPotion>());
    nextRoom_ = startRoom_;
    ctx_.roomIndex = 0;
    ctx_.roomTitle.clear();
    ++ctx_.generation;
}

bool Game::mainMenu() {
    while (true) {
        ui::line();
        ui::dump("  DUNGEON EXPEDITION");
        ui::line();
        int choice = ctx_.input.automatic()
                         ? 1
                         : ctx_.input.pick("Dungeon Expedition", {"New game", "Quit"});
        if (choice == 1) {
            newGame();
            return true;
        }
        return false;
    }
}

void Game::autoEquip() {
    auto& gear = ctx_.inventory.gear;
    for (auto& hero : ctx_.party.members()) {
        if (gear.empty()) return;
        if (!hero->equipment()) {
            hero->equip(std::move(gear.back()));
            gear.pop_back();
        }
    }
}

void Game::manageEquipment() {
    auto& gear = ctx_.inventory.gear;
    if (gear.empty()) {
        ui::print("You have no spare equipment.");
        return;
    }
    std::vector<std::string> pieces;
    for (const auto& g : gear) pieces.push_back(g->describe());
    int g = ctx_.input.pick("Choose a piece of equipment", pieces, true);
    if (g == 0) return;

    auto& heroes = ctx_.party.members();
    std::vector<std::string> names;
    for (const auto& hero : heroes) {
        std::string text = hero->name();
        if (hero->equipment()) text += "  (wearing " + hero->equipment()->describe() + ")";
        names.push_back(text);
    }
    int h = ctx_.input.pick("Equip it on", names, true);
    if (h == 0) return;
    auto piece = std::move(gear[g - 1]);
    gear.erase(gear.begin() + (g - 1));
    ui::print("  " + heroes[h - 1]->name() + " equips " + piece->describe());
    auto old = heroes[h - 1]->equip(std::move(piece));
    if (old) gear.push_back(std::move(old));
}

void Game::useItemOutsideBattle() {
    auto& items = ctx_.inventory.items;
    if (items.empty()) {
        ui::print("You have no items.");
        return;
    }
    std::vector<std::string> names;
    for (const auto& item : items) names.push_back(item->name());
    int pick = ctx_.input.pick("Choose an item", names, true);
    if (pick == 0) return;
    auto& heroes = ctx_.party.members();
    std::vector<std::string> targets;
    for (const auto& hero : heroes) targets.push_back(hero->status());
    int h = ctx_.input.pick("Use it on", targets, true);
    if (h == 0) return;
    if (!heroes[h - 1]->alive()) {
        ui::print("That hero cannot use items.");
        return;
    }
    items[pick - 1]->use(*heroes[h - 1]);
    items.erase(items.begin() + (pick - 1));
}

bool Game::betweenRooms() {
    if (ctx_.input.automatic()) {
        autoEquip();
        return true;
    }
    while (true) {
        ui::line();
        ui::dump("Next: room " + std::to_string(nextRoom_ + 1) + " of " +
                 std::to_string(dungeon_.size()));
        ctx_.party.print();
        int choice = ctx_.input.pick(
            "Prepare for room " + std::to_string(nextRoom_ + 1) + " of " + std::to_string(dungeon_.size()),
            {"Enter the next room", "Equipment", "Use an item", "Quit"});
        switch (choice) {
            case 1: return true;
            case 2: manageEquipment(); break;
            case 3: useItemOutsideBattle(); break;
            default: return false;
        }
    }
}

void Game::run() {
    ctx_.input.attach(&ctx_);
    while (mainMenu()) {
        playDungeon();
        if (ctx_.input.automatic()) return;
    }
}

void Game::playDungeon() {
    ctx_.roomCount = static_cast<int>(dungeon_.size());
    while (nextRoom_ < static_cast<int>(dungeon_.size())) {
        if (!betweenRooms()) {
            ui::print("See you next time.");
            return;
        }
        Room& room = dungeon_.room(nextRoom_);
        ctx_.roomTitle = room.title();
        ctx_.roomIndex = nextRoom_ + 1;
        ui::line();
        ui::print("=== Room " + std::to_string(nextRoom_ + 1) + "/" + std::to_string(dungeon_.size()) +
                  ": " + room.title() + " ===");
        if (room.enter(ctx_) == RoomResult::Defeated) {
            ui::line();
            ui::print("GAME OVER - the party was defeated.");
            ctx_.input.showEnd("GAME OVER", false);
            return;
        }
        ++nextRoom_;
    }
    ui::line();
    ui::print("*** YOU WIN! The Dragon is defeated and the dungeon is cleared. ***");
    ctx_.input.showEnd("VICTORY!", true);
}
