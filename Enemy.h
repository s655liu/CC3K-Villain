#ifndef ENEMY_H
#define ENEMY_H

#include "Character.h"
#include <cstdlib>
#include <memory>

class Treasure;

enum class EnemyRace { HUMAN, DWARF, ELF, ORC, MERCHANT, DRAGON, HALFLING };

class Enemy : public Character {
    EnemyRace raceType;
    bool hostile;
    std::weak_ptr<Treasure> guardedHoard;
    static bool merchantsHostile;

public:
    Enemy(EnemyRace race)
        : Character(0, 0, 0, "", '?'), raceType(race), hostile(true) {
        if (race == EnemyRace::MERCHANT) hostile = merchantsHostile;
        switch (race) {
            case EnemyRace::HUMAN:    hp = maxHp = 140; atk = 20; def = 20; name = "Human";    symbol = 'H'; break;
            case EnemyRace::DWARF:    hp = maxHp = 100; atk = 20; def = 30; name = "Dwarf";    symbol = 'W'; break;
            case EnemyRace::ELF:      hp = maxHp = 140; atk = 30; def = 10; name = "Elf";      symbol = 'E'; break;
            case EnemyRace::ORC:      hp = maxHp = 180; atk = 30; def = 25; name = "Orc";      symbol = 'O'; break;
            case EnemyRace::MERCHANT: hp = maxHp = 30;  atk = 70; def = 5;  name = "Merchant"; symbol = 'M'; break;
            case EnemyRace::DRAGON:   hp = maxHp = 150; atk = 20; def = 20; name = "Dragon";   symbol = 'D'; break;
            case EnemyRace::HALFLING: hp = maxHp = 100; atk = 15; def = 20; name = "Halfling"; symbol = 'L'; break;
        }
    }

    EnemyRace getRace() const { return raceType; }
    bool isHostile() const { return hostile; }
    void setHostile(bool h) { hostile = h; }

    void setGuardedHoard(const std::shared_ptr<Treasure>& hoard) { guardedHoard = hoard; }
    std::shared_ptr<Treasure> getGuardedHoard() const { return guardedHoard.lock(); }

    bool willHit() const {
        return (rand() % 2 != 0);
    }

    bool isEvading() const {
        if (raceType == EnemyRace::HALFLING) {
            return (rand() % 2 == 0);
        }
        return false;
    }

    static void setMerchantsHostile(bool h) { merchantsHostile = h; }
    static bool areMerchantsHostile() { return merchantsHostile; }
};

#endif
