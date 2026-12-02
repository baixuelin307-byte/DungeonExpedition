#pragma once
#include "Common.h"

class Character;

class Equipment {
public:
    Equipment(std::string name, int attack, int defense, int hp)
        : name_(std::move(name)), attack_(attack), defense_(defense), hp_(hp) {}
    const std::string& name() const { return name_; }
    int attackBonus() const { return attack_; }
    int defenseBonus() const { return defense_; }
    int hpBonus() const { return hp_; }
    std::string describe() const;

private:
    std::string name_;
    int attack_;
    int defense_;
    int hp_;
};

class Item {
public:
    virtual ~Item() = default;
    virtual std::string name() const = 0;
    virtual std::string tag() const = 0;
    virtual void use(Character& target) = 0;
};

class HealthPotion : public Item {
public:
    std::string name() const override { return "Health Potion (+40 HP)"; }
    std::string tag() const override { return "HealthPotion"; }
    void use(Character& target) override;
};

class ManaPotion : public Item {
public:
    std::string name() const override { return "Mana Potion (+15 MP)"; }
    std::string tag() const override { return "ManaPotion"; }
    void use(Character& target) override;
};

std::unique_ptr<Item> makeItem(const std::string& tag);

struct Inventory {
    std::vector<std::unique_ptr<Item>> items;
    std::vector<std::unique_ptr<Equipment>> gear;
};
