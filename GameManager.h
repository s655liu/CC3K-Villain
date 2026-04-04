#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include "Floor.h"
#include <string>

class GameManager {
    Floor currentFloor;
    int floorNumber;
    std::string latestLog;
    bool gameOver;

public:
    GameManager();
    void startGame(PlayerRace race);
    void nextFloor();
    void movePlayer(int dx, int dy);
    void attackEnemy(int x, int y);
    void usePotion(int x, int y);
    
    void enemyTurn();
    void checkLevelUp();

    const Floor& getFloor() const { return currentFloor; }
    std::string getLog() const { return latestLog; }
    bool isGameOver() const { return gameOver; }
    int getFloorNumber() const { return floorNumber; }

private:
    void spawnEntities();
    void generateFloor();
};

#endif
