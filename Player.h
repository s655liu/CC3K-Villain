#ifndef PLAYER_H
#define PLAYER_H

#include "Character.h"

enum class PlayerRace { SHADE, DROW, VAMPIRE, TROLL, GOBLIN };

class Player : public Character {
    PlayerRace raceType;
    int gold;

public:
    Player(PlayerRace race)
        : Character(0, 0, 0, "", '@'), raceType(race), gold(0) {
        switch (race) {
            case PlayerRace::SHADE:   hp = maxHp = 125; atk = 25; def = 25; name = "Shade"; break;
            case PlayerRace::DROW:    hp = maxHp = 150; atk = 25; def = 15; name = "Drow"; break;
            case PlayerRace::VAMPIRE: hp = 50; maxHp = 0; atk = 25; def = 25; name = "Vampire"; break; // 0 = no max HP
            case PlayerRace::TROLL:   hp = maxHp = 120; atk = 25; def = 15; name = "Troll"; break;
            case PlayerRace::GOBLIN:  hp = maxHp = 110; atk = 15; def = 20; name = "Goblin"; break;
        }
    }

    PlayerRace getRace() const { return raceType; }
    int getGold() const { return gold; }
    void addGold(int g) { gold += g; }

    bool hasMaxHP() const override { return raceType != PlayerRace::VAMPIRE; }
    int getAtk() const override { return atk + atkBoost; }
    int getDef() const override { return def + defBoost; }

    void addAtkBoost(int a) { atkBoost += a; if (atk + atkBoost < 0) atkBoost = -atk; }
    void addDefBoost(int d) { defBoost += d; if (def + defBoost < 0) defBoost = -def; }
    
    void resetBoosts() {
        atkBoost = 0;
        defBoost = 0;
    }

    void endTurn() {
        if (!isDead() && raceType == PlayerRace::TROLL) {
            setHP(hp + 5);
        }
    }

    void onHit(Character& enemy) {
        if (raceType == PlayerRace::VAMPIRE) {
            // Vampires gain 5 HP on hit, but lose 5 HP against Dwarves
            if (enemy.getSymbol() == 'W') setHP(hp - 5);
            else setHP(hp + 5);
        }
    }

    float getPotionMagnifier() const {
        return (raceType == PlayerRace::DROW) ? 1.5f : 1.0f;
    }

    void onKill() {
        if (raceType == PlayerRace::GOBLIN) {
            gold += 5;
        }
    }

private:
    int atkBoost = 0;
    int defBoost = 0;
};

#endif
