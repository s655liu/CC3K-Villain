#include "GameManager.h"
#include "Potion.h"
#include "Treasure.h"
#include <cmath>

#include "Enemy.h"

GameManager::GameManager() : floorNumber(1), gameOver(false) {}

void GameManager::startGame(PlayerRace race) {
    floorNumber = 1;
    gameOver = false;
    Enemy::setMerchantsHostile(false);
    
    currentFloor.reset();
    currentFloor.initLayout();
    
    auto player = std::make_shared<Player>(race);
    currentFloor.setPlayer(player);
    
    // Spawn player in a random floor tile
    int px, py;
    do {
        px = rand() % Floor::WIDTH;
        py = rand() % Floor::HEIGHT;
    } while (currentFloor.getCell(px, py).getType() != CellType::FLOOR);
    player->setPosition(px, py);

    spawnEntities();
    latestLog = "Loaded Floor " + std::to_string(floorNumber) + ". Welcome, " + player->getName() + "!";
}

void GameManager::nextFloor() {
    floorNumber++;
    auto p = currentFloor.getPlayer();
    
    currentFloor.reset();
    currentFloor.initLayout();
    currentFloor.setPlayer(p);
    
    // Spawn player in a random floor tile
    int px, py;
    do {
        px = rand() % Floor::WIDTH;
        py = rand() % Floor::HEIGHT;
    } while (currentFloor.getCell(px, py).getType() != CellType::FLOOR);
    p->setPosition(px, py);

    spawnEntities();
    latestLog = "Ascended to Floor " + std::to_string(floorNumber) + ". Keep going!";
}

void GameManager::spawnEntities() {
    // 10 Potions
    for (int i = 0; i < 10; ++i) {
        int x, y;
        do { x = rand() % Floor::WIDTH; y = rand() % Floor::HEIGHT; } 
        while (currentFloor.getCell(x, y).getType() != CellType::FLOOR);
        currentFloor.addItem(std::make_shared<Potion>(x, y, (PotionType)(rand() % 6)));
    }

    // 10 Gold piles
    for (int i = 0; i < 10; ++i) {
        int x, y;
        do { x = rand() % Floor::WIDTH; y = rand() % Floor::HEIGHT; } 
        while (currentFloor.getCell(x, y).getType() != CellType::FLOOR);
        currentFloor.addItem(std::make_shared<Treasure>(x, y, (GoldType)(rand() % 4)));
    }

    // 20 Enemies
    for (int i = 0; i < 20; ++i) {
        int x, y;
        do { x = rand() % Floor::WIDTH; y = rand() % Floor::HEIGHT; } 
        while (currentFloor.getCell(x, y).getType() != CellType::FLOOR || (x == currentFloor.getPlayer()->getX() && y == currentFloor.getPlayer()->getY()));
        
        EnemyRace race = (EnemyRace)(rand() % 7);
        currentFloor.addEnemy(std::make_shared<Enemy>(race));
        currentFloor.getEnemies().back()->setPosition(x, y);
    }
    
    // Stairway
    int sx, sy;
    do { sx = rand() % Floor::WIDTH; sy = rand() % Floor::HEIGHT; } 
    while (currentFloor.getCell(sx, sy).getType() != CellType::FLOOR);
    currentFloor.setCell(sx, sy, CellType::STAIRWAY);
}

void GameManager::movePlayer(int dx, int dy) {
    if (gameOver) return;
    auto p = currentFloor.getPlayer();
    int nx = p->getX() + dx;
    int ny = p->getY() + dy;

    // 1. Boundary & Collision Check
    if (nx < 0 || nx >= Floor::WIDTH || ny < 0 || ny >= Floor::HEIGHT) return;
    if (!currentFloor.getCell(nx, ny).isWalkable()) return;

    // 2. Combat Check
    bool attacked = false;
    for (auto& enemy : currentFloor.getEnemies()) {
        if (!enemy->isDead() && enemy->getX() == nx && enemy->getY() == ny) {
            attackEnemy(nx, ny);
            attacked = true;
            break;
        }
    }
    if (attacked) return; // Attack took the turn

    // 3. Update Position
    p->setPosition(nx, ny);
    latestLog = "Player moves.";

    // 4. Special Tile Check (Stairway)
    if (currentFloor.getCell(nx, ny).getType() == CellType::STAIRWAY) {
        if (floorNumber >= 5) {
            gameOver = true;
            latestLog = "VICTORY! You conquered the dungeon with " + std::to_string(p->getGold()) + " gold!";
            return;
        } else {
            nextFloor();
            return;
        }
    }

    // 5. Item Interaction (Auto-pickup Gold)
    for (auto it = currentFloor.getItems().begin(); it != currentFloor.getItems().end(); ) {
        auto item = *it;
        if (item->getX() == nx && item->getY() == ny) {
            if (auto gold = std::dynamic_pointer_cast<Treasure>(item)) {
                p->addGold(gold->getValue());
                latestLog = "Player picked up Gold (+" + std::to_string(gold->getValue()) + ")!";
                it = currentFloor.getItems().erase(it);
                continue;
            }
        }
        ++it;
    }

    // 6. End Player Turn (Enemies move)
    enemyTurn();
}

void GameManager::attackEnemy(int x, int y) {
    auto p = currentFloor.getPlayer();
    for (auto& enemy : currentFloor.getEnemies()) {
        if (!enemy->isDead() && enemy->getX() == x && enemy->getY() == y) {
            // Section 2.2: Halfling has 50% chance to cause player to miss.
            if (enemy->isEvading()) {
                latestLog = "Player attacks " + enemy->getName() + " but MISSES!";
            } else {
                int dmg = p->calculateDamageTo(*enemy);
                enemy->takeDamage(dmg);
                p->onHit(*enemy);
                latestLog = "Player deals " + std::to_string(dmg) + " damage to " + enemy->getName() + ".";
                
                if (enemy->isDead()) {
                    latestLog += " " + enemy->getName() + " is slain!";
                    p->onKill(); // Goblin bonus
                    // Section 2.2: Killing a Merchant makes all Merchants hostile
                    if (enemy->getRace() == EnemyRace::MERCHANT) {
                        Enemy::setMerchantsHostile(true);
                        for (auto& e : currentFloor.getEnemies()) {
                            if (e->getRace() == EnemyRace::MERCHANT) e->setHostile(true);
                        }
                    }
                }
            }
            enemyTurn();
            return;
        }
    }
}

void GameManager::usePotion(int dx, int dy) {
    auto p = currentFloor.getPlayer();
    int nx = p->getX() + dx;
    int ny = p->getY() + dy;

    for (auto it = currentFloor.getItems().begin(); it != currentFloor.getItems().end(); ++it) {
        auto item = *it;
        if (item->getX() == nx && item->getY() == ny) {
            if (auto pot = std::dynamic_pointer_cast<Potion>(item)) {
                // Section 2.3.1: All potions have effect magnified by race (Drow)
                pot->use(*p);
                latestLog = "Player used " + pot->getName() + "!";
                currentFloor.getItems().erase(it);
                enemyTurn();
                return;
            }
        }
    }
    latestLog = "No potion there!";
}

void GameManager::enemyTurn() {
    auto p = currentFloor.getPlayer();
    for (auto& enemy : currentFloor.getEnemies()) {
        if (enemy->isDead()) continue;
        
        // Section 2.2: Merchant/Dragon behavior (only attack if player is in 1-block radius)
        bool inRange = std::abs(enemy->getX() - p->getX()) <= 1 && std::abs(enemy->getY() - p->getY()) <= 1;
        
        if (inRange && enemy->isHostile()) {
            // Sector 2.2: Elf gets two attacks against every race except drow.
            int attacks = (enemy->getRace() == EnemyRace::ELF && p->getRace() != PlayerRace::DROW) ? 2 : 1;
            for(int i=0; i<attacks; ++i) {
                if (enemy->willHit()) {
                    int dmg = enemy->calculateDamageTo(*p);
                    p->takeDamage(dmg);
                    latestLog += "\n" + enemy->getName() + " deals " + std::to_string(dmg) + " damage to Player.";
                    if (p->isDead()) {
                        gameOver = true;
                        latestLog += "\nYOU DIED. Game Over.";
                        return;
                    }
                } else {
                    latestLog += "\n" + enemy->getName() + " misses attack.";
                }
            }
        } else if (!inRange) {
            // Random move
            // Section 2.2: Dragons are stationary.
            if (enemy->getRace() == EnemyRace::DRAGON) continue;

            int attempts = 10;
            while (attempts--) {
                int r = rand() % 4;
                int dx = (r == 0) ? 1 : (r == 1) ? -1 : 0;
                int dy = (r == 2) ? 1 : (r == 3) ? -1 : 0;
                int nx = enemy->getX() + dx;
                int ny = enemy->getY() + dy;
                // Section 2.2: Enemy can never leave the room it was spawned in.
                // For now we check if it is still a FLOOR cell (passage/door not allowed)
                if (currentFloor.getCell(nx, ny).getType() == CellType::FLOOR) {
                    enemy->setPosition(nx, ny);
                    break;
                }
            }
        }
    }
    p->endTurn();
}
