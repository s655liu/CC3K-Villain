#ifndef POTION_H
#define POTION_H

#include "Item.h"
#include "Player.h"

enum class PotionType { RH, BA, BD, PH, WA, WD };

class Potion : public Item {
    PotionType type;

public:
    Potion(int x, int y, PotionType type)
        : Item(x, y, 'P', "Potion"), type(type) {}

    void use(Player& player) {
        float multiplier = player.getPotionMagnifier();
        
        switch (type) {
            case PotionType::RH: player.setHP(player.getHP() + (int)(10 * multiplier)); break;
            case PotionType::BA: player.addAtkBoost((int)(5 * multiplier)); break;
            case PotionType::BD: player.addDefBoost((int)(5 * multiplier)); break;
            case PotionType::PH: player.setHP(player.getHP() - (int)(10 * multiplier)); break;
            case PotionType::WA: player.addAtkBoost(-(int)(5 * multiplier)); break;
            case PotionType::WD: player.addDefBoost(-(int)(5 * multiplier)); break;
        }
    }

    std::string getTypeName() const {
        switch (type) {
            case PotionType::RH: return "Restore Health (RH)";
            case PotionType::BA: return "Boost Atk (BA)";
            case PotionType::BD: return "Boost Def (BD)";
            case PotionType::PH: return "Poison Health (PH)";
            case PotionType::WA: return "Wound Atk (WA)";
            case PotionType::WD: return "Wound Def (WD)";
        }
        return "Potion";
    }

    PotionType getType() const { return type; }
};

#endif
