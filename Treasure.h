#ifndef TREASURE_H
#define TREASURE_H

#include "Item.h"

enum class GoldType { SMALL, NORMAL, MERCHANT_HOARD, DRAGON_HOARD };

class Treasure : public Item {
    GoldType type;
    int value;

public:
    Treasure(int x, int y, GoldType type)
        : Item(x, y, 'G', "Gold"), type(type) {
        collectible = (type != GoldType::DRAGON_HOARD);
        switch (type) {
            case GoldType::SMALL:          value = 1; break;
            case GoldType::NORMAL:         value = 2; break;
            case GoldType::MERCHANT_HOARD: value = 4; break;
            case GoldType::DRAGON_HOARD:   value = 6; break;
        }
    }

    int getValue() const { return value; }
    GoldType getType() const { return type; }
    bool isCollectible() const { return collectible; }
    void setCollectible(bool c) { collectible = c; }

private:
    bool collectible;
};

#endif
