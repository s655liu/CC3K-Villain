#ifndef CHARACTER_H
#define CHARACTER_H

#include <string>
#include <cmath>
#include <utility>

class Character {
protected:
    int hp, maxHp, atk, def;
    std::string name;
    int x, y;
    char symbol;

public:
    Character(int hp, int atk, int def, std::string name, char symbol)
        : hp(hp), maxHp(hp), atk(atk), def(def), name(std::move(name)), x(0), y(0), symbol(symbol) {}

    virtual ~Character() = default;

    int getHP() const { return hp; }
    int getMaxHP() const { return maxHp; }
    virtual bool hasMaxHP() const { return maxHp > 0; }
    virtual int getAtk() const { return atk; }
    virtual int getDef() const { return def; }
    std::string getName() const { return name; }
    char getSymbol() const { return symbol; }
    
    void setPosition(int nx, int ny) { x = nx; y = ny; }
    int getX() const { return x; }
    int getY() const { return y; }

    virtual void takeDamage(int damage) {
        if (damage < 0) damage = 0;
        hp -= damage;
        if (hp < 0) hp = 0;
    }

    bool isDead() const { return hp <= 0; }

    // Damage(Defender) = ceiling((100 / (100 + Def(Defender))) * Atk(Attacker))
    int calculateDamageTo(const Character& defender) const {
        double factor = 100.0 / (100.0 + defender.getDef());
        double bonus = 1.0;
        // Orcs deal 50% more damage to Goblins
        if (name == "Orc" && defender.getName() == "Goblin") bonus = 1.5;
        return (int)std::ceil(factor * getAtk() * bonus);
    }
    
    void setHP(int nhp) {
        if (nhp < 0) nhp = 0;
        if (hasMaxHP() && nhp > maxHp) nhp = maxHp;
        hp = nhp;
    }
};

#endif
