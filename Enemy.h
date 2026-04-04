#ifndef ENEMY_H
#define ENEMY_H

#include "Character.h"
#include <cstdlib>

enum class EnemyRace { HUMAN, DWARF, ELF, ORC, MERCHANT, DRAGON, HALFLING };

class Enemy : public Character {
    EnemyRace raceType;
    bool hostile;
    static bool merchantsHostile;

public:
    Enemy(EnemyRace race)
        : Character(0, 0, 0, "", '?'), raceType(race), hostile(true) {
        if (race == EnemyRace::MERCHANT && !merchantsHostile) hostile = false;
        switch (race) {
            case EnemyRace::HUMAN:   hp = maxHp = 140; atk = 20; def = 20; name = "Human"; symbol = 'H'; break;
            case EnemyRace::DWARF:   hp = maxHp = 100; atk = 20; def = 30; name = "Dwarf"; symbol = 'W'; break;
            case EnemyRace::ELF:     hp = maxHp = 140; atk = 30; def = 10; name = "Elf"; symbol = 'E'; break;
            case EnemyRace::ORC:     hp = maxHp = 180; atk = 30; def = 25; name = "Orc"; symbol = 'O'; break;
            case EnemyRace::MERCHANT:hp = maxHp = 30;  atk = 70; def = 5;  name = "Merchant"; symbol = 'M'; hostile = false; break;
            case EnemyRace::DRAGON:  hp = maxHp = 150; atk = 20; def = 20; name = "Dragon"; symbol = 'D'; break;
            case EnemyRace::HALFLING:hp = maxHp = 100; atk = 15; def = 20; name = "Halfling"; symbol = 'L'; break;
        }
    }

    EnemyRace getRace() const { return raceType; }
    bool isHostile() const { return hostile; }
    void setHostile(bool h) { hostile = h; }

    bool willHit() const {
        // Section 2.5: Enemies miss 50% of the time.
        if (rand() % 2 == 0) return false;
        return true;
    }

    bool isEvading() const {
        // Section 2.2: Halfling has 50% chance to cause player to miss.
        if (raceType == EnemyRace::HALFLING) {
            return (rand() % 2 == 0);
        }
        return false;
    }

    static void setMerchantsHostile(bool h) { merchantsHostile = h; }
    static bool areMerchantsHostile() { return merchantsHostile; }
};

#endif
