#ifndef ITEM_H
#define ITEM_H

#include <string>
#include <utility>

class Item {
protected:
    int x, y;
    char symbol;
    std::string name;

public:
    Item(int x, int y, char symbol, std::string name)
        : x(x), y(y), symbol(symbol), name(std::move(name)) {}

    virtual ~Item() = default;

    int getX() const { return x; }
    int getY() const { return y; }
    char getSymbol() const { return symbol; }
    std::string getName() const { return name; }
};

#endif
