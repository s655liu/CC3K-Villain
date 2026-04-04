#ifndef CHARACTER_H
#define CHARACTER_H

#include <string>
#include <cmath>

class Character {
protected:
    int hp, maxHp, atk, def;
    std::string name;
    int x, y;
    char symbol;

public:
    Character(int hp, int atk, int def, std::string name, char symbol)
        : hp(hp), maxHp(hp), atk(atk), def(def), name(name), symbol(symbol), x(0), y(0) {}

    virtual ~Character() {}

    int getHP() const { return hp; }
    int getMaxHP() const { return maxHp; }
    int getAtk() const { return atk; }
    int getDef() const { return def; }
    std::string getName() const { return name; }
    char getSymbol() const { return symbol; }
    
    void setPosition(int nx, int ny) { x = nx; y = ny; }
    int getX() const { return x; }
    int getY() const { return y; }

    virtual void takeDamage(int damage) {
        hp -= damage;
        if (hp < 0) hp = 0;
    }

    bool isDead() const { return hp <= 0; }

    // Damage Formula from PDF Section 2.5
    // Damage(Defender) = ceiling((100 / (100 + Def(Defender))) * Atk(Attacker))
    int calculateDamageTo(const Character& defender) const {
        double factor = 100.0 / (100.0 + defender.getDef());
        double bonus = 1.0;
        // Section 2.2: Orcs deal 50% more damage to Goblins
        if (name == "Orc" && defender.getName() == "Goblin") bonus = 1.5;
        return (int)std::ceil(factor * atk * bonus);
    }
    
    void setHP(int nhp) { hp = nhp; if (hp > maxHp) hp = maxHp; }
    void addAtk(int a) { atk += a; if (atk < 0) atk = 0; }
    void addDef(int d) { def += d; if (def < 0) def = 0; }
};

#endif
