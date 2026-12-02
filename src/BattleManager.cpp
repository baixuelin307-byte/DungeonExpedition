#include "BattleManager.h"

#include "Skill.h"

bool BattleManager::anyAlive(const Enemies& enemies) {
    for (const auto& e : enemies) if (e->alive()) return true;
    return false;
}

void BattleManager::printState(const Enemies& enemies) const {
    ui::dump("Enemies:");
    for (const auto& e : enemies) {
        ui::dump("  " + e->status() + (e->alive() ? "" : "  (down)"));
    }
    ui::dump("Party:");
    ctx_.party.print();
}

bool BattleManager::run(Enemies& enemies) {

    struct ViewGuard {
        GameContext& c;
        ~ViewGuard() { c.enemies = nullptr; c.active = nullptr; c.round = 0; }
    } guard{ctx_};
    ++ctx_.generation;
    ctx_.enemies = &enemies;

    int round = 1;
    while (true) {
        if (round > 80) {
            ui::print("The fight drags on too long and the party retreats.");
            return false;
        }
        ui::line();
        ctx_.round = round;
        ui::dump("Round " + std::to_string(round++));
        printState(enemies);

        for (auto& hero : ctx_.party.members()) {
            if (!hero->alive()) continue;
            if (!anyAlive(enemies)) break;
            hero->beginTurn();
            if (!hero->alive()) {
                ui::print("  " + hero->name() + " falls to the poison!");
                continue;
            }
            ctx_.active = hero.get();
            heroTurn(*hero, enemies);
            ctx_.active = nullptr;
        }
        if (!anyAlive(enemies)) return true;
        if (ctx_.party.allDown()) return false;

        for (auto& enemy : enemies) {
            if (!enemy->alive()) continue;
            enemy->beginTurn();
            if (!enemy->alive()) {
                ui::print("  " + enemy->name() + " dies from the poison!");
                continue;
            }
            std::vector<Character*> heroes = ctx_.party.living();
            if (heroes.empty()) break;
            ctx_.active = enemy.get();
            enemy->act(heroes);
            ctx_.active = nullptr;
        }
        if (ctx_.party.allDown()) return false;
        if (!anyAlive(enemies)) return true;
    }
}

void BattleManager::heroTurn(Hero& hero, Enemies& enemies) {
    while (true) {
        ui::line();
        ui::dump(hero.name() + "'s turn   " + hero.status());
        auto& skills = hero.skills();
        int count = static_cast<int>(skills.size());
        std::vector<std::string> labels;
        std::vector<bool> enabled;
        for (int i = 0; i < count; ++i) {
            const Skill& s = *skills[i];
            std::string text = s.name() + "  [" + s.describe() + ", MP " + std::to_string(s.mpCost()) + "]";
            if (s.remaining() > 0) text += "  (cooldown " + std::to_string(s.remaining()) + ")";
            else if (hero.mp() < s.mpCost()) text += "  (not enough MP)";
            labels.push_back(text);
            enabled.push_back(s.ready(hero));
        }
        if (!ctx_.inventory.items.empty()) {
            labels.push_back("Use item (" + std::to_string(ctx_.inventory.items.size()) + ")");
            enabled.push_back(true);
        }

        int choice = ctx_.input.pick(hero.name() + "'s turn - choose an action", labels, false, enabled);
        if (choice <= count) {
            Skill& skill = *skills[choice - 1];
            if (!skill.ready(hero)) {
                ui::print("  That skill is not ready.");
                continue;
            }
            Character* target = pickTarget(hero, skill.target(), enemies);
            if (!target) continue;
            skill.use(hero, *target);
            return;
        }
        if (useItem()) return;
    }
}

Character* BattleManager::pickTarget(Hero& hero, TargetType type, Enemies& enemies) {
    if (type == TargetType::Self) return &hero;

    if (type == TargetType::Ally) return pickFrom(ctx_.party.living());

    std::vector<Character*> candidates;
    for (auto& e : enemies) if (e->alive()) candidates.push_back(e.get());
    return pickFrom(candidates);
}

Character* BattleManager::pickFrom(const std::vector<Character*>& candidates) {
    if (candidates.empty()) return nullptr;
    std::vector<std::string> labels;
    for (const Character* c : candidates) labels.push_back(c->status());
    int pick = ctx_.input.pick("Choose a target", labels, true);
    if (pick == 0) return nullptr;
    return candidates[pick - 1];
}

bool BattleManager::useItem() {
    auto& items = ctx_.inventory.items;
    std::vector<std::string> names;
    for (const auto& item : items) names.push_back(item->name());
    int pick = ctx_.input.pick("Choose an item", names, true);
    if (pick == 0) return false;
    Character* target = pickFrom(ctx_.party.living());
    if (!target) return false;
    items[pick - 1]->use(*target);
    items.erase(items.begin() + (pick - 1));
    return true;
}
