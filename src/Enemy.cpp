#include "Enemy.h"

#include "Skill.h"

namespace {

Character* weakestOf(std::vector<Character*>& heroes) {
    return *std::min_element(heroes.begin(), heroes.end(),
                             [](Character* a, Character* b) { return a->hp() < b->hp(); });
}

Character* randomOf(std::vector<Character*>& heroes) {
    return heroes[randInt(0, static_cast<int>(heroes.size()) - 1)];
}

class AggressiveBehavior : public EnemyBehavior {
public:
    void act(Enemy& self, std::vector<Character*>& heroes) override {
        self.skills()[0]->use(self, *weakestOf(heroes));
    }
};

class RandomBehavior : public EnemyBehavior {
public:
    void act(Enemy& self, std::vector<Character*>& heroes) override {
        self.skills()[0]->use(self, *randomOf(heroes));
    }
};

class CautiousBehavior : public EnemyBehavior {
public:
    void act(Enemy& self, std::vector<Character*>& heroes) override {
        Skill& heal = *self.skills()[1];
        if (self.hp() * 10 < self.maxHp() * 4 && heal.ready(self)) {
            heal.use(self, self);
        } else {
            self.skills()[0]->use(self, *randomOf(heroes));
        }
    }
};

class EnragedBehavior : public EnemyBehavior {
public:
    void act(Enemy& self, std::vector<Character*>& heroes) override {
        Skill& breath = *self.skills()[1];
        if (breath.ready(self)) {
            ui::print("  " + self.name() + " breathes fire on the whole party!");
            breath.useOnAll(self, heroes);
        } else {
            self.skills()[0]->use(self, *weakestOf(heroes));
        }
    }
};

}

Enemy::Enemy(std::string name, int hp, int mp, int attack, int defense,
             std::unique_ptr<EnemyBehavior> behavior)
    : Character(std::move(name), hp, mp, attack, defense), behavior_(std::move(behavior)) {}

void Enemy::act(std::vector<Character*>& heroes) {
    if (!heroes.empty()) behavior_->act(*this, heroes);
}

void Enemy::setBehavior(std::unique_ptr<EnemyBehavior> behavior) {
    behavior_ = std::move(behavior);
}

Boss::Boss() : Enemy("Dragon", 340, 99, 22, 7, std::make_unique<AggressiveBehavior>()) {
    addSkill(std::make_unique<AttackSkill>("Bite", 1.0, 0, 0));
    addSkill(std::make_unique<AttackSkill>("Flame Breath", 1.3, 0, 3));
}

int Boss::takeDamage(int rawDamage) {
    int dealt = Enemy::takeDamage(rawDamage);
    if (!enraged_ && alive() && hp() <= maxHp() / 2) {
        enraged_ = true;
        buffAttack(6);
        setBehavior(std::make_unique<EnragedBehavior>());
        ui::print("  *** The Dragon roars and enters PHASE 2! Its attacks grow stronger. ***");
    }
    return dealt;
}

std::unique_ptr<Enemy> makeEnemy(const std::string& id) {
    if (id == "Goblin") {
        auto e = std::make_unique<Enemy>("Goblin", 55, 99, 14, 2, std::make_unique<AggressiveBehavior>());
        e->addSkill(std::make_unique<AttackSkill>("Claw", 1.0, 0, 0));
        return e;
    }
    if (id == "Skeleton") {
        auto e = std::make_unique<Enemy>("Skeleton", 70, 99, 15, 5, std::make_unique<RandomBehavior>());
        e->addSkill(std::make_unique<AttackSkill>("Bone Strike", 1.0, 0, 0));
        return e;
    }
    if (id == "DarkPriest") {
        auto e = std::make_unique<Enemy>("Dark Priest", 60, 99, 12, 3, std::make_unique<CautiousBehavior>());
        e->addSkill(std::make_unique<AttackSkill>("Curse Bolt", 1.0, 0, 0));
        e->addSkill(std::make_unique<HealSkill>("Dark Heal", 20, 0, 3, TargetType::Self));
        return e;
    }
    if (id == "Dragon") return std::make_unique<Boss>();
    return nullptr;
}
