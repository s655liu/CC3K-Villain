# CC3K-Villain (Final Premium)

A high-performance graphical Rogue-lite dungeon crawler developed in C++. This project is a modern, windowed implementation of the ChamberCrawler3000 (CC3K) specification, utilizing the **olcPixelGameEngine**.

## 🎮 Key Features

- **High-Resolution Graphics**: 32-bit color rendering with dynamic sprite masking and transparency.
- **Multiple Hero Races**: 
  - **Shade**: Balanced starter.
  - **Drow**: Enhanced potion effects.
  - **Vampire**: Life-steal on hit.
  - **Troll**: Passive health regeneration.
  - **Goblin**: Earns extra gold from slain enemies.
- **Dynamic Dungeon**: 5 unique chambers connected by a complex passage system.
- **Smart Enemy AI**: Combat-ready enemies with race-specific traits (e.g., Merchant hostiles, Elf multi-attack).
- **Pro Graphics**: Dynamic Field of View (FOV) and "Pulsing" player highlights for visibility.

## 🛠️ Build System

The project uses a standard **Makefile** for fast, incremental builds on Windows (MinGW/GCC).

### Prerequisites
- [MinGW-w64](https://www.mingw-w64.org/) (GCC 12+)
- `make` (or `mingw32-make`)

### Compiling
To build the game, run the following in your terminal:
```powershell
make
```
*Note: If you haven't set up an alias, use `mingw32-make`.*

### Running
Once compiled, launch the game with:
```powershell
./cc3k.exe
```

## ⌨️ Controls

- **Movement**: `WASD`, `Arrow Keys`, `QEZC` (diagonals), or `Numpad` (including diagonals).
- **Attack**: Walk into an enemy, or press `F` then a direction key.
- **Use Potion**: Press `U` then a direction key to consume an adjacent potion (`Esc` to cancel).
- **Wait**: `.` (period) or `Spacebar` to skip a turn.
- **Restart**: Press `R` to return to the menu and start a new run.
- **Mouse**: 
  - Click adjacent tiles to move.
  - Use the mouse in the Main Menu to select your hero race.

## 📁 Repository Structure

- `main.cpp`: Core game loop and rendering engine.
- `GameManager.cpp`: State management and combat logic.
- `Floor.cpp`: Procedural map layout and collision.
- `assets/`: Generated high-resolution character and environment sprites.
- `Makefile`: Optimized build instructions.

---  
