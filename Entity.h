#ifndef ENTITY_H
#define ENTITY_H

#include <string>

enum class EntityType { PLAYER, ENEMY, ITEM, POTION, GOLD };
enum class Race { SHADE, DROW, VAMPIRE, TROLL, GOBLIN, HUMAN, DWARF, ELF, ORC, MERCHANT, DRAGON, HALFLING };

class Entity {
public:
    int x, y;
    int hp, maxHp, atk, def;
    int gold;
    std::string name;
    char symbol;
    EntityType type;
    Race race;

    Entity(int x, int y, int hp, int atk, int def, std::string name, char symbol, EntityType type, Race race)
        : x(x), y(y), hp(hp), atk(atk), def(def), name(name), symbol(symbol), type(type), race(race) {
        maxHp = hp;
        gold = 0;
    }

    virtual ~Entity() {}

    void takeDamage(int damage) {
        hp -= damage;
        if (hp < 0) hp = 0;
    }

    bool isDead() const { return hp <= 0; }

    int calculateDamage(const Entity& defender) const {
        double factor = 100.0 / (100.0 + defender.def);
        return (int)(factor * atk + 0.999999); // ceiling
    }
};

#endif
