#ifndef POTION_H
#define POTION_H

#include "Item.h"
#include "Player.h"

enum class PotionType { RH, BA, BD, PH, WA, WD };

class Potion : public Item {
    PotionType type;
    bool discovered;

public:
    Potion(int x, int y, PotionType type)
        : Item(x, y, 'P', "Potion"), type(type), discovered(false) {}

    void use(Player& player) {
        double multiplier = (player.getRace() == PlayerRace::DROW) ? 1.5 : 1.0;
        
        switch (type) {
            case PotionType::RH: player.setHP(player.getHP() + (int)(10 * multiplier)); break;
            case PotionType::BA: player.addAtkBoost((int)(5 * multiplier)); break;
            case PotionType::BD: player.addDefBoost((int)(5 * multiplier)); break;
            case PotionType::PH: player.setHP(player.getHP() - (int)(10 * multiplier)); break;
            case PotionType::WA: player.addAtkBoost(-(int)(5 * multiplier)); break;
            case PotionType::WD: player.addDefBoost(-(int)(5 * multiplier)); break;
        }
        discovered = true;
    }

    PotionType getType() const { return type; }
};

#endif
