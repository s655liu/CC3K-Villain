#ifndef FLOOR_H
#define FLOOR_H

#include "Cell.h"
#include "Character.h"
#include "Item.h"
#include "Player.h"
#include "Enemy.h"
#include <vector>
#include <memory>

class Floor {
public:
    static const int WIDTH = 79;
    static const int HEIGHT = 25;

    Floor();
    void initLayout(int floorNum);
    void reset();

    Cell getCell(int x, int y) const;
    void setCell(int x, int y, CellType type);

    std::shared_ptr<Player> getPlayer() const { return player; }
    void setPlayer(std::shared_ptr<Player> p) { player = p; }

    void addEnemy(std::shared_ptr<Enemy> e) { enemies.push_back(e); }
    void addItem(std::shared_ptr<Item> i) { items.push_back(i); }

    const std::vector<std::shared_ptr<Enemy>>& getEnemies() const { return enemies; }
    std::vector<std::shared_ptr<Enemy>>& getEnemies() { return enemies; }
    const std::vector<std::shared_ptr<Item>>& getItems() const { return items; }
    std::vector<std::shared_ptr<Item>>& getItems() { return items; }

private:
    Cell grid[HEIGHT][WIDTH];
    std::shared_ptr<Player> player;
    std::vector<std::shared_ptr<Enemy>> enemies;
    std::vector<std::shared_ptr<Item>> items;
};

#endif
