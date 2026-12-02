#pragma once
#include "Character.h"

class Enemy;

class EnemyBehavior {
public:
    virtual ~EnemyBehavior() = default;
    virtual void act(Enemy& self, std::vector<Character*>& heroes) = 0;
};

class Enemy : public Character {
public:
    Enemy(std::string name, int hp, int mp, int attack, int defense,
          std::unique_ptr<EnemyBehavior> behavior);
    std::string typeTag() const override { return "Enemy:" + name(); }

    void act(std::vector<Character*>& heroes);
    void setBehavior(std::unique_ptr<EnemyBehavior> behavior);

private:
    std::unique_ptr<EnemyBehavior> behavior_;
};

class Boss : public Enemy {
public:
    Boss();
    int takeDamage(int rawDamage) override;
    bool enraged() const { return enraged_; }

private:
    bool enraged_ = false;
};

std::unique_ptr<Enemy> makeEnemy(const std::string& id);
