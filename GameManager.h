#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include "Floor.h"
#include <string>

class GameManager {
    Floor currentFloor;
    int floorNumber;
    std::string latestLog;
    bool gameOver;
    bool victory;

public:
    GameManager();
    void startGame(PlayerRace race);
    void nextFloor();
    void movePlayer(int dx, int dy);
    void attackEnemy(int x, int y);
    void usePotion(int dx, int dy);
    void waitTurn();
    
    void enemyTurn();

    const Floor& getFloor() const { return currentFloor; }
    std::string getLog() const { return latestLog; }
    bool isGameOver() const { return gameOver; }
    bool isVictory() const { return victory; }
    int getFloorNumber() const { return floorNumber; }

private:
    bool isTileOccupied(int x, int y) const;
    bool findRandomFreeFloorTile(int& outX, int& outY) const;
    void spawnEntities();
};

#endif
