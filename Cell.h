#ifndef CELL_H
#define CELL_H

enum class CellType { WALL_V, WALL_H, FLOOR, DOORWAY, PASSAGE, STAIRWAY, EMPTY };

class Cell {
    CellType type;
    char symbol;

public:
    Cell(CellType type = CellType::EMPTY) : type(type) {
        switch (type) {
            case CellType::WALL_V:   symbol = '|'; break;
            case CellType::WALL_H:   symbol = '-'; break;
            case CellType::FLOOR:    symbol = '.'; break;
            case CellType::DOORWAY:  symbol = '+'; break;
            case CellType::PASSAGE:  symbol = '#'; break;
            case CellType::STAIRWAY: symbol = '\\'; break;
            case CellType::EMPTY:    symbol = ' '; break;
        }
    }

    CellType getType() const { return type; }
    char getSymbol() const { return symbol; }
    bool isWalkable() const {
        return type == CellType::FLOOR || type == CellType::DOORWAY || type == CellType::PASSAGE || type == CellType::STAIRWAY;
    }
};

#endif
