#pragma once
#include "Common.h"
#include "StatusEffect.h"

class Skill;
class Equipment;

class Character {
public:
    Character(std::string name, int hp, int mp, int attack, int defense);
    virtual ~Character();

    virtual std::string typeTag() const = 0;

    const std::string& name() const { return name_; }
    int hp() const { return hp_; }
    int maxHp() const;
    int mp() const { return mp_; }
    int maxMp() const { return maxMp_; }
    int attack() const;
    int defense() const;
    bool alive() const { return hp_ > 0; }

    virtual int takeDamage(int rawDamage);
    int loseHp(int amount);
    int heal(int amount);
    void restoreMp(int amount);
    bool spendMp(int amount);
    void buffAttack(int amount) { baseAttack_ += amount; }

    void addEffect(std::unique_ptr<StatusEffect> effect);
    void beginTurn();

    void addSkill(std::unique_ptr<Skill> skill);
    std::vector<std::unique_ptr<Skill>>& skills() { return skills_; }
    const std::vector<std::unique_ptr<Skill>>& skills() const { return skills_; }

    std::unique_ptr<Equipment> equip(std::unique_ptr<Equipment> gear);
    const Equipment* equipment() const { return equipment_.get(); }

    void setHp(int hp);
    void setMp(int mp);
    void fullRestore();
    void clearEffects();
    std::string status() const;
    std::vector<std::string> effectNames() const;

private:
    std::string name_;
    int baseMaxHp_;
    int maxMp_;
    int baseAttack_;
    int baseDefense_;
    int hp_;
    int mp_;
    std::vector<std::unique_ptr<Skill>> skills_;
    std::vector<std::unique_ptr<StatusEffect>> effects_;
    std::unique_ptr<Equipment> equipment_;
};
