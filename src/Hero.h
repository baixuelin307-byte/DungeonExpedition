#pragma once
#include "Character.h"

class Hero : public Character {
public:
    using Character::Character;
};

class Warrior : public Hero {
public:
    Warrior();
    std::string typeTag() const override { return "Warrior"; }
};

class Mage : public Hero {
public:
    Mage();
    std::string typeTag() const override { return "Mage"; }
};

class Healer : public Hero {
public:
    Healer();
    std::string typeTag() const override { return "Healer"; }
};

std::unique_ptr<Hero> makeHero(const std::string& tag);
