#include "GameManager.h"
#include "Potion.h"
#include "Treasure.h"
#include "Enemy.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>

GameManager::GameManager() : floorNumber(1), gameOver(false), victory(false) {}

bool GameManager::isTileOccupied(int x, int y) const {
    auto p = currentFloor.getPlayer();
    if (p && p->getX() == x && p->getY() == y) return true;
    for (const auto& item : currentFloor.getItems()) {
        if (item->getX() == x && item->getY() == y) return true;
    }
    for (const auto& enemy : currentFloor.getEnemies()) {
        if (!enemy->isDead() && enemy->getX() == x && enemy->getY() == y) return true;
    }
    return false;
}

bool GameManager::findRandomFreeFloorTile(int& outX, int& outY) const {
    for (int attempt = 0; attempt < 200; ++attempt) {
        int x = rand() % Floor::WIDTH;
        int y = rand() % Floor::HEIGHT;
        if (currentFloor.getCell(x, y).getType() == CellType::FLOOR && !isTileOccupied(x, y)) {
            outX = x;
            outY = y;
            return true;
        }
    }
    // Fallback deterministic scan so we never infinite-loop
    std::vector<std::pair<int, int>> candidates;
    for (int y = 0; y < Floor::HEIGHT; ++y) {
        for (int x = 0; x < Floor::WIDTH; ++x) {
            if (currentFloor.getCell(x, y).getType() == CellType::FLOOR && !isTileOccupied(x, y)) {
                candidates.emplace_back(x, y);
            }
        }
    }
    if (candidates.empty()) return false;
    auto chosen = candidates[rand() % candidates.size()];
    outX = chosen.first;
    outY = chosen.second;
    return true;
}

void GameManager::startGame(PlayerRace race) {
    floorNumber = 1;
    gameOver = false;
    victory = false;
    Enemy::setMerchantsHostile(false);
    
    currentFloor.reset();
    currentFloor.initLayout(floorNumber);
    currentFloor.setPlayer(nullptr);
    
    auto player = std::make_shared<Player>(race);
    int px = 0, py = 0;
    if (findRandomFreeFloorTile(px, py)) {
        player->setPosition(px, py);
    }
    currentFloor.setPlayer(player);

    spawnEntities();
    latestLog = "Loaded Floor " + std::to_string(floorNumber) + ". Welcome, " + player->getName() + "!";
}

void GameManager::nextFloor() {
    floorNumber++;
    auto p = currentFloor.getPlayer();
    
    currentFloor.reset();
    currentFloor.initLayout(floorNumber);
    currentFloor.setPlayer(nullptr);
    
    int px = 0, py = 0;
    if (findRandomFreeFloorTile(px, py)) {
        p->setPosition(px, py);
    }
    currentFloor.setPlayer(p);

    spawnEntities();
    p->resetBoosts();
    latestLog = "Ascended to Floor " + std::to_string(floorNumber) + ". Keep going!";
}

void GameManager::spawnEntities() {
    // Stairway (never overlaps player)
    int sx = 0, sy = 0;
    if (findRandomFreeFloorTile(sx, sy)) {
        currentFloor.setCell(sx, sy, CellType::STAIRWAY);
    }

    // 10 Potions
    for (int i = 0; i < 10; ++i) {
        int x = 0, y = 0;
        if (!findRandomFreeFloorTile(x, y)) break;
        currentFloor.addItem(std::make_shared<Potion>(x, y, static_cast<PotionType>(rand() % 6)));
    }

    // 10 Gold piles (Small, Normal, or Dragon Hoard with a linked Dragon; no random Merchant Hoards)
    for (int i = 0; i < 10; ++i) {
        int x = 0, y = 0;
        if (!findRandomFreeFloorTile(x, y)) break;

        int roll = rand() % 10;
        GoldType gType = (roll < 5) ? GoldType::NORMAL : (roll < 8 ? GoldType::SMALL : GoldType::DRAGON_HOARD);

        if (gType == GoldType::DRAGON_HOARD) {
            // Find an unoccupied adjacent floor tile for the guarding Dragon
            std::vector<std::pair<int, int>> adjSpots;
            for (int ox = -1; ox <= 1; ++ox) {
                for (int oy = -1; oy <= 1; ++oy) {
                    if (ox == 0 && oy == 0) continue;
                    int dx = x + ox, dy = y + oy;
                    if (currentFloor.getCell(dx, dy).getType() == CellType::FLOOR && !isTileOccupied(dx, dy)) {
                        adjSpots.emplace_back(dx, dy);
                    }
                }
            }
            if (!adjSpots.empty()) {
                auto hoard = std::make_shared<Treasure>(x, y, GoldType::DRAGON_HOARD);
                currentFloor.addItem(hoard);

                auto spot = adjSpots[rand() % adjSpots.size()];
                auto dragon = std::make_shared<Enemy>(EnemyRace::DRAGON);
                dragon->setPosition(spot.first, spot.second);
                dragon->setGuardedHoard(hoard);
                currentFloor.addEnemy(dragon);
            } else {
                // Fallback to collectible normal gold so no un-unlockable hoard is left behind
                currentFloor.addItem(std::make_shared<Treasure>(x, y, GoldType::NORMAL));
            }
        } else {
            currentFloor.addItem(std::make_shared<Treasure>(x, y, gType));
        }
    }

    // 20 Mobile Enemies (Dragons are spawned alongside their hoards above)
    static const EnemyRace mobileRaces[] = {
        EnemyRace::HUMAN, EnemyRace::DWARF, EnemyRace::ELF,
        EnemyRace::ORC, EnemyRace::MERCHANT, EnemyRace::HALFLING
    };
    for (int i = 0; i < 20; ++i) {
        int x = 0, y = 0;
        if (!findRandomFreeFloorTile(x, y)) break;
        EnemyRace race = mobileRaces[rand() % 6];
        auto enemy = std::make_shared<Enemy>(race);
        enemy->setPosition(x, y);
        currentFloor.addEnemy(enemy);
    }
}

void GameManager::movePlayer(int dx, int dy) {
    if (gameOver) return;
    auto p = currentFloor.getPlayer();
    if (!p) return;
    int nx = p->getX() + dx;
    int ny = p->getY() + dy;

    // 1. Boundary & Collision Check
    if (nx < 0 || nx >= Floor::WIDTH || ny < 0 || ny >= Floor::HEIGHT) return;
    if (!currentFloor.getCell(nx, ny).isWalkable()) return;

    // 2. Combat Check
    for (auto& enemy : currentFloor.getEnemies()) {
        if (!enemy->isDead() && enemy->getX() == nx && enemy->getY() == ny) {
            attackEnemy(nx, ny);
            return; // Attack took the turn
        }
    }

    // 2b. Blocking Item Check (Potions & guarded Dragon Hoards cannot be walked onto)
    for (const auto& item : currentFloor.getItems()) {
        if (item->getX() == nx && item->getY() == ny) {
            if (std::dynamic_pointer_cast<Potion>(item)) {
                latestLog = "A potion is there! Press U + direction to drink it.";
                return;
            }
            if (auto gold = std::dynamic_pointer_cast<Treasure>(item)) {
                if (!gold->isCollectible()) {
                    latestLog = "The Dragon Hoard is protected! Slay its Dragon first.";
                    return;
                }
            }
        }
    }

    // 3. Update Position
    p->setPosition(nx, ny);
    latestLog = "Player moves.";

    // 4. Special Tile Check (Stairway)
    if (currentFloor.getCell(nx, ny).getType() == CellType::STAIRWAY) {
        if (floorNumber >= 5) {
            gameOver = true;
            victory = true;
            latestLog = "VICTORY! You conquered the dungeon with " + std::to_string(p->getGold()) + " gold!";
            return;
        } else {
            nextFloor();
            return;
        }
    }

    // 5. Item Interaction (Auto-pickup Gold)
    int pickedGold = 0;
    for (auto it = currentFloor.getItems().begin(); it != currentFloor.getItems().end(); ) {
        auto item = *it;
        if (item->getX() == nx && item->getY() == ny) {
            if (auto gold = std::dynamic_pointer_cast<Treasure>(item)) {
                if (gold->isCollectible()) {
                    pickedGold += gold->getValue();
                    it = currentFloor.getItems().erase(it);
                    continue;
                }
            }
        }
        ++it;
    }
    if (pickedGold > 0) {
        p->addGold(pickedGold);
        latestLog = "Player picked up Gold (+" + std::to_string(pickedGold) + ")!";
    }

    // 6. End Player Turn (Enemies move)
    enemyTurn();
}

void GameManager::attackEnemy(int x, int y) {
    if (gameOver) return;
    auto p = currentFloor.getPlayer();
    if (!p) return;

    for (auto& enemy : currentFloor.getEnemies()) {
        if (!enemy->isDead() && enemy->getX() == x && enemy->getY() == y) {
            // Attacking any Merchant immediately makes all Merchants hostile
            if (enemy->getRace() == EnemyRace::MERCHANT && !Enemy::areMerchantsHostile()) {
                Enemy::setMerchantsHostile(true);
                for (auto& e : currentFloor.getEnemies()) {
                    if (e->getRace() == EnemyRace::MERCHANT) e->setHostile(true);
                }
            }

            if (enemy->isEvading()) {
                latestLog = "Player attacks " + enemy->getName() + " but MISSES!";
            } else {
                int dmg = p->calculateDamageTo(*enemy);
                enemy->takeDamage(dmg);
                p->onHit(*enemy);
                latestLog = "Player deals " + std::to_string(dmg) + " damage to " + enemy->getName() + ".";

                if (p->isDead()) {
                    gameOver = true;
                    latestLog += "\nYOU DIED. Game Over.";
                    return;
                }
                
                if (enemy->isDead()) {
                    latestLog += " " + enemy->getName() + " is slain!";
                    p->onKill(); // Goblin bonus
                    
                    if (enemy->getRace() == EnemyRace::HUMAN) {
                        int ex = enemy->getX(), ey = enemy->getY();
                        // Place second normal pile on a free adjacent tile if available; otherwise drop a single 4-gold hoard
                        bool placedSecond = false;
                        for (int ox = -1; ox <= 1 && !placedSecond; ++ox) {
                            for (int oy = -1; oy <= 1 && !placedSecond; ++oy) {
                                if (ox == 0 && oy == 0) continue;
                                int ax = ex + ox, ay = ey + oy;
                                if (currentFloor.getCell(ax, ay).getType() == CellType::FLOOR && !isTileOccupied(ax, ay)) {
                                    currentFloor.addItem(std::make_shared<Treasure>(ex, ey, GoldType::NORMAL));
                                    currentFloor.addItem(std::make_shared<Treasure>(ax, ay, GoldType::NORMAL));
                                    placedSecond = true;
                                }
                            }
                        }
                        if (!placedSecond) {
                            currentFloor.addItem(std::make_shared<Treasure>(ex, ey, GoldType::MERCHANT_HOARD));
                        }
                    } else if (enemy->getRace() == EnemyRace::MERCHANT) {
                        currentFloor.addItem(std::make_shared<Treasure>(enemy->getX(), enemy->getY(), GoldType::MERCHANT_HOARD));
                    } else if (enemy->getRace() == EnemyRace::DRAGON) {
                        if (auto hoard = enemy->getGuardedHoard()) {
                            hoard->setCollectible(true);
                        } else {
                            // Fallback if hoard wasn't explicitly linked
                            for (auto& item : currentFloor.getItems()) {
                                if (auto g = std::dynamic_pointer_cast<Treasure>(item)) {
                                    if (g->getType() == GoldType::DRAGON_HOARD &&
                                        std::abs(g->getX() - enemy->getX()) <= 1 &&
                                        std::abs(g->getY() - enemy->getY()) <= 1) {
                                        g->setCollectible(true);
                                    }
                                }
                            }
                        }
                    } else {
                        int val = (rand() % 2 == 0) ? 1 : 2;
                        p->addGold(val);
                        latestLog += " (+" + std::to_string(val) + " gold)";
                    }
                }
            }
            enemyTurn();
            return;
        }
    }
    latestLog = "Nothing to attack there.";
}

void GameManager::usePotion(int dx, int dy) {
    if (gameOver) return;
    auto p = currentFloor.getPlayer();
    if (!p) return;
    int nx = p->getX() + dx;
    int ny = p->getY() + dy;

    for (auto it = currentFloor.getItems().begin(); it != currentFloor.getItems().end(); ++it) {
        auto item = *it;
        if (item->getX() == nx && item->getY() == ny) {
            if (auto pot = std::dynamic_pointer_cast<Potion>(item)) {
                std::string potName = pot->getTypeName();
                pot->use(*p);
                latestLog = "Player used " + potName + "!";
                currentFloor.getItems().erase(it);
                if (p->isDead()) {
                    gameOver = true;
                    latestLog += "\nYOU DIED. Game Over.";
                    return;
                }
                enemyTurn();
                return;
            }
        }
    }
    latestLog = "No potion there!";
}

void GameManager::waitTurn() {
    if (gameOver) return;
    latestLog = "Player waits.";
    enemyTurn();
}

void GameManager::enemyTurn() {
    if (gameOver) return;
    auto p = currentFloor.getPlayer();
    if (!p) return;
    auto& enemies = currentFloor.getEnemies();

    // Sort enemies by position (row-by-row, left-to-right)
    std::sort(enemies.begin(), enemies.end(), [](const std::shared_ptr<Enemy>& a, const std::shared_ptr<Enemy>& b) {
        if (a->getY() != b->getY()) return a->getY() < b->getY();
        return a->getX() < b->getX();
    });

    for (auto& enemy : enemies) {
        if (enemy->isDead()) continue;
        
        bool inRange = std::abs(enemy->getX() - p->getX()) <= 1 && std::abs(enemy->getY() - p->getY()) <= 1;
        
        bool dragonAggro = false;
        if (enemy->getRace() == EnemyRace::DRAGON) {
            if (auto hoard = enemy->getGuardedHoard()) {
                if (std::abs(hoard->getX() - p->getX()) <= 1 && std::abs(hoard->getY() - p->getY()) <= 1) {
                    dragonAggro = true;
                }
            }
        }

        if ((inRange || dragonAggro) && enemy->isHostile()) {
            int attacks = (enemy->getRace() == EnemyRace::ELF && p->getRace() != PlayerRace::DROW) ? 2 : 1;
            for (int i = 0; i < attacks; ++i) {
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
        } else if ((!inRange || !enemy->isHostile()) && enemy->getRace() != EnemyRace::DRAGON) {
            // Random 8-directional move onto unoccupied floor tile
            static const int dirs[8][2] = {
                {-1, -1}, {0, -1}, {1, -1},
                {-1,  0},          {1,  0},
                {-1,  1}, {0,  1}, {1,  1}
            };
            int start = rand() % 8;
            for (int step = 0; step < 8; ++step) {
                int idx = (start + step) % 8;
                int nx = enemy->getX() + dirs[idx][0];
                int ny = enemy->getY() + dirs[idx][1];
                if (currentFloor.getCell(nx, ny).getType() == CellType::FLOOR && !isTileOccupied(nx, ny)) {
                    enemy->setPosition(nx, ny);
                    break;
                }
            }
        }
    }
    p->endTurn();
    
    // Remove dead enemies from the map
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), 
        [](const std::shared_ptr<Enemy>& e) { return e->isDead(); }), enemies.end());
}
