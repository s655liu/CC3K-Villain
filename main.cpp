#define OLC_PGE_APPLICATION
#include "olcPixelGameEngine.h"
#include "GameManager.h"
#include <vector>
#include <string>

class CC3KVillain : public olc::PixelGameEngine {
    GameManager game;
    bool inMenu = true;
    int tileSize = 48;
    int viewDistance = 15; 
    enum class InputMode { MOVE, POTION } mode = InputMode::MOVE;
    olc::vf2d vCameraPos = { 0, 0 };
    std::map<char, olc::Renderable> sprAssets;
    float fTotalTime = 0.0f;
    int statsX = 1100;
    int statsY = 40;

public:
    CC3KVillain() { sAppName = "CC3K-Villain (Final Premium)"; }

private:
    void renderStats() {
        auto p = game.getFloor().getPlayer();
        if (!p) return;
        
        // HUD Background
        FillRect(statsX - 20, 0, 1400 - (statsX - 20), 800, olc::Pixel(15, 15, 25));
        DrawLine(statsX - 20, 0, statsX - 20, 800, olc::Pixel(60, 60, 80));

        DrawString((int32_t)statsX, (int32_t)statsY, "RACE: " + p->getName(), olc::WHITE, 2u);
        
        // Gold Icon
        float gScale = 32.0f / sprAssets['G'].Sprite()->width;
        DrawDecal({(float)statsX, (float)statsY + 40}, sprAssets['G'].Decal(), {gScale, gScale});
        DrawString((int32_t)statsX + 45, (int32_t)statsY + 48, std::to_string(p->getGold()), olc::YELLOW, 2u);
        
        DrawString((int32_t)statsX, (int32_t)statsY + 90, "FLOOR: " + std::to_string(game.getFloorNumber()), olc::CYAN, 2u);
        
        // HP Bar
        DrawString((int32_t)statsX, (int32_t)statsY + 140, "HP:", olc::WHITE, 2u);
        DrawRect((int32_t)statsX + 60, (int32_t)statsY + 140, 230, 25, olc::GREY);
        float hpPerc = (float)p->getHP() / (float)p->getMaxHP();
        if (hpPerc < 0) hpPerc = 0;
        olc::Pixel hpCol = hpPerc < 0.25f ? olc::RED : (hpPerc < 0.5f ? olc::YELLOW : olc::GREEN);
        FillRect((int32_t)statsX + 62, (int32_t)statsY + 142, (int)(226 * hpPerc), 21, hpCol);
        DrawString((int32_t)statsX + 100, (int32_t)statsY + 145, std::to_string(p->getHP()) + " / " + std::to_string(p->getMaxHP()), olc::BLACK, 1u);

        DrawString((int32_t)statsX, (int32_t)statsY + 190, "ATK: " + std::to_string(p->getAtk()), olc::Pixel(255, 100, 100), 2u);
        DrawString((int32_t)statsX, (int32_t)statsY + 220, "DEF: " + std::to_string(p->getDef()), olc::Pixel(100, 100, 255), 2u);

        // Action Log
        DrawString((int32_t)statsX, (int32_t)statsY + 280, "ACTION LOG:", olc::YELLOW, 1u);
        DrawRect(statsX, statsY + 300, 310, 250, olc::DARK_GREY);
        std::string log = game.getLog();
        if (mode == InputMode::POTION) {
            log = "--- POTION MODE ---\nDIRECTIONS (WASD) TO DRINK\nOR ESC TO CANCEL";
            DrawRect(statsX, statsY + 300, 310, 250, olc::RED);
        }
        DrawString((int32_t)statsX + 5, (int32_t)statsY + 305, log, olc::WHITE, 1u);
        
        // Controls hint
        DrawString(statsX, statsY + 580, "WASD / ARROWS - MOVE", olc::GREY, 1);
        DrawString(statsX, statsY + 600, "QEZC - DIAGONALS", olc::GREY, 1);
        DrawString(statsX, statsY + 620, "R - RESTART | U - POTION", olc::GREY, 1);
    }

public:
    bool OnUserCreate() override {
        srand((unsigned int)time(NULL));

        auto LoadM = [&](char sym, std::string path, bool mask = true) {
            sprAssets[sym].Load(path);
            if (mask && sprAssets[sym].Sprite()) {
                olc::Sprite* s = sprAssets[sym].Sprite();
                olc::Pixel key = s->GetPixel(0, 0); // Use corner as key
                for (int i = 0; i < s->width * s->height; i++) {
                    olc::Pixel& p = s->GetData()[i];
                    // Remove corner color-key
                    if (p == key) p = olc::BLANK;
                    // Also remove "near-white" and common checkers
                    else if (p.r > 200 && p.g > 200 && p.b > 200) p = olc::BLANK;
                    else if (p.r == 192 && p.g == 192 && p.b == 192) p = olc::BLANK;
                }
                sprAssets[sym].Decal()->Update(); 
            }
        };

        // Load Sprites
        LoadM('@', "assets/player.png");
        LoadM('H', "assets/human.png");
        LoadM('W', "assets/dwarf.png");
        LoadM('E', "assets/elf.png");
        LoadM('O', "assets/orc.png");
        LoadM('M', "assets/merchant.png");
        LoadM('D', "assets/dragon.png");
        LoadM('L', "assets/halfling.png");
        
        // Tiles (Wall/Floor don't need mask to avoid gaps)
        LoadM('.', "assets/floor.png", false);
        LoadM('#', "assets/floor.png", false); 
        LoadM('-', "assets/wall.png", false);
        LoadM('|', "assets/wall.png", false);
        LoadM('+', "assets/door.png", false);
        LoadM('\\', "assets/stairs.png", false);
        
        // Items
        LoadM('P', "assets/potion.png");
        LoadM('G', "assets/treasure.png");

        return true;
    }

    bool OnUserUpdate(float fElapsedTime) override {
        if (inMenu) {
            Clear(olc::BLACK);
            DrawString(300, 80, "CHAMBER CRAWLER 3000", olc::YELLOW, 3);
            DrawString(450, 120, "VILLAIN PREMIUM EDITION", olc::RED, 1);
            
            // Menu Selection
            DrawString(350, 200, "SELECT YOUR RACE:", olc::WHITE, 2);
            DrawString(350, 250, "1: SHADE (Default)", olc::CYAN, 2);
            DrawString(350, 280, "2: DROW (Strong Potions)", olc::CYAN, 2);
            DrawString(350, 310, "3: VAMPIRE (Gain HP on Hit)", olc::CYAN, 2);
            DrawString(350, 340, "4: TROLL (HP Regen)", olc::CYAN, 2);
            DrawString(350, 370, "5: GOBLIN (Steal Gold)", olc::CYAN, 2);

            // Scale menu character
            float mScale = 256.0f / (float)sprAssets['@'].Sprite()->width;
            DrawDecal({950, 220}, sprAssets['@'].Decal(), {mScale, mScale});
            
            DrawString(400, 500, "Press a key (1-5) to start", olc::GREY, 1);

            auto start = [&](PlayerRace race) {
                game.startGame(race);
                inMenu = false;
                // Snap camera immediately
                auto p = game.getFloor().getPlayer();
                vCameraPos = { (float)p->getX() * tileSize, (float)p->getY() * tileSize };
            };

            if (GetKey(olc::Key::K1).bPressed) start(PlayerRace::SHADE);
            if (GetKey(olc::Key::K2).bPressed) start(PlayerRace::DROW);
            if (GetKey(olc::Key::K3).bPressed) start(PlayerRace::VAMPIRE);
            if (GetKey(olc::Key::K4).bPressed) start(PlayerRace::TROLL);
            if (GetKey(olc::Key::K5).bPressed) start(PlayerRace::GOBLIN);

            // Mouse selection
            if (GetMouse(0).bPressed) {
                int mx = GetMouseX(), my = GetMouseY();
                // Check if click is within the menu text area
                if (mx > 340 && mx < 800) {
                    if (my >= 245 && my < 275) start(PlayerRace::SHADE);
                    else if (my >= 275 && my < 305) start(PlayerRace::DROW);
                    else if (my >= 305 && my < 335) start(PlayerRace::VAMPIRE);
                    else if (my >= 335 && my < 365) start(PlayerRace::TROLL);
                    else if (my >= 365 && my < 400) start(PlayerRace::GOBLIN);
                }
                // Check if click is on the character sprite (starts with Shade)
                if (mx >= 950 && mx <= 1206 && my >= 220 && my <= 476) {
                    start(PlayerRace::SHADE);
                }
            }
            
            return true;
        }

        if (game.isGameOver()) {
            Clear(olc::BLACK);
            DrawString(300, 300, "GAME OVER", olc::RED, 10);
            DrawString(300, 450, game.getLog(), olc::WHITE, 2);
            DrawString(300, 550, "Press R to Return to Menu", olc::YELLOW, 2);
            if (GetKey(olc::Key::R).bPressed) inMenu = true;
            return true;
        }

        fTotalTime += fElapsedTime;

        // Camera Logic
        auto player = game.getFloor().getPlayer();
        olc::vf2d vTargetPos = { (float)player->getX() * (float)tileSize, (float)player->getY() * (float)tileSize };
        
        // Manual interpolate
        vCameraPos.x += (vTargetPos.x - vCameraPos.x) * 10.0f * fElapsedTime;
        vCameraPos.y += (vTargetPos.y - vCameraPos.y) * 10.0f * fElapsedTime;

        // Camera Clamping: Ensure the camera doesn't show areas outside the map (79x25)
        float mapWidth = (float)Floor::WIDTH * (float)tileSize;
        float mapHeight = (float)Floor::HEIGHT * (float)tileSize;
        float viewW = 1080.0f / 2.0f; // Center of screen area (Stats start at 1100-20)
        float viewH = 800.0f / 2.0f;

        if (vCameraPos.x < viewW) vCameraPos.x = viewW;
        if (vCameraPos.y < viewH) vCameraPos.y = viewH;
        if (vCameraPos.x > mapWidth - viewW) vCameraPos.x = mapWidth - viewW;
        if (vCameraPos.y > mapHeight - viewH) vCameraPos.y = mapHeight - viewH;

        // World-to-Screen Transform
        auto WorldToScreen = [&](olc::vf2d world) {
            return olc::vf2d(world.x - vCameraPos.x + viewW, world.y - vCameraPos.y + viewH);
        };

        // Action Input
        int dx = 0, dy = 0;
        if (GetKey(olc::Key::UP).bPressed || GetKey(olc::Key::W).bPressed) dy = -1;
        else if (GetKey(olc::Key::DOWN).bPressed || GetKey(olc::Key::S).bPressed) dy = 1;
        else if (GetKey(olc::Key::LEFT).bPressed || GetKey(olc::Key::A).bPressed) dx = -1;
        else if (GetKey(olc::Key::RIGHT).bPressed || GetKey(olc::Key::D).bPressed) dx = 1;
        else if (GetKey(olc::Key::Q).bPressed) { dx = -1; dy = -1; }
        else if (GetKey(olc::Key::E).bPressed) { dx = 1; dy = -1; }
        else if (GetKey(olc::Key::Z).bPressed) { dx = -1; dy = 1; }
        else if (GetKey(olc::Key::C).bPressed) { dx = 1; dy = 1; }

        if (dx != 0 || dy != 0) {
            if (mode == InputMode::POTION) {
                game.usePotion(dx, dy);
                mode = InputMode::MOVE;
            } else {
                game.movePlayer(dx, dy);
            }
        }

        if (GetKey(olc::Key::R).bPressed) inMenu = true;
        if (GetKey(olc::Key::U).bPressed) mode = InputMode::POTION;
        if (GetKey(olc::Key::ESCAPE).bPressed) mode = InputMode::MOVE;

        // Space/Period to WAIT
        if (GetKey(olc::Key::PERIOD).bPressed || GetKey(olc::Key::SPACE).bPressed) game.enemyTurn();

        // Mouse to MOVE (Click adjacent tile)
        if (GetMouse(0).bPressed) {
            olc::vf2d vMouseWorld = { (float)GetMouseX(), (float)GetMouseY() };
            olc::vf2d vTargetWorld = { vMouseWorld.x + vCameraPos.x - 450.0f, vMouseWorld.y + vCameraPos.y - 360.0f };
            
            int tx = (int)std::floor(vTargetWorld.x / (float)tileSize);
            int ty = (int)std::floor(vTargetWorld.y / tileSize);
            
            int pdx = tx - player->getX();
            int pdy = ty - player->getY();
            
            if (std::abs(pdx) <= 1 && std::abs(pdy) <= 1 && (pdx != 0 || pdy != 0)) {
                game.movePlayer(pdx, pdy);
            }
        }

        const Floor& floor = game.getFloor();
        
        // Draw total darkness then a base dungeon stone flavor
        Clear(olc::BLACK); 
        // Filling the designated game area with a solid base (to prevent gaps)
        FillRect(0, 0, statsX - 20, 800, olc::Pixel(20, 20, 30));

        // Helper to draw scaled decal
        auto DrawS = [&](olc::vf2d worldPos, char sym, olc::Pixel tint = olc::WHITE) {
            olc::vf2d sPos = WorldToScreen(worldPos);
            // Clipping: Don't draw if it overlaps the HUD
            if (sPos.x > (float)statsX - 20 - (float)tileSize) return;

            if (sprAssets.count(sym)) {
                olc::Renderable& r = sprAssets[sym];
                // Overlap by 0.5f to eliminate "black squares" grid gaps
                float scaleX = ((float)tileSize + 0.5f) / (float)r.Sprite()->width;
                float scaleY = ((float)tileSize + 0.5f) / (float)r.Sprite()->height;
                DrawDecal(sPos, r.Decal(), {scaleX, scaleY}, tint);
            }
        };

        // 1. Draw Tiles
        for (int y = 0; y < Floor::HEIGHT; ++y) {
            for (int x = 0; x < Floor::WIDTH; ++x) {
                float dist = std::sqrt(std::pow(x - player->getX(), 2) + std::pow(y - player->getY(), 2));
                if (dist > viewDistance) continue; 

                Cell cell = floor.getCell(x, y);
                char sym = cell.getSymbol();
                if (sym == ' ') continue;
                if (cell.getType() == CellType::WALL_H || cell.getType() == CellType::WALL_V) sym = '-';
                
                float alpha = std::max(0.1f, 1.0f - (dist / (float)viewDistance));
                DrawS({(float)x * tileSize, (float)y * tileSize}, sym, olc::PixelF(alpha, alpha, alpha));
            }
        }

        // 2. Draw Items
        for (auto& item : floor.getItems()) {
            float dist = std::sqrt(std::pow(item->getX() - player->getX(), 2) + std::pow(item->getY() - player->getY(), 2));
            if (dist <= viewDistance) {
                DrawS({(float)item->getX() * tileSize, (float)item->getY() * tileSize}, item->getSymbol());
            }
        }

        // 3. Draw Enemies
        for (auto& enemy : floor.getEnemies()) {
            if (enemy->isDead()) continue;
            float dist = std::sqrt(std::pow(enemy->getX() - player->getX(), 2) + std::pow(enemy->getY() - player->getY(), 2));
            if (dist <= viewDistance) {
                DrawS({(float)enemy->getX() * tileSize, (float)enemy->getY() * tileSize}, enemy->getSymbol());
            }
        }

        // 4. Draw Player
        float pulse = (sin(fTotalTime * 6.0f) * 0.5f + 0.5f) * 0.5f + 0.2f; 
        olc::Pixel highlightCol = olc::PixelF(1.0f, 0.9f, 0.1f, pulse); 
        
        olc::vf2d pWorldPos = {(float)player->getX() * tileSize, (float)player->getY() * tileSize};
        FillRectDecal(WorldToScreen(pWorldPos), {(float)tileSize, (float)tileSize}, highlightCol);
        
        DrawS(pWorldPos, '@');

        renderStats();

        return true;
    }
};

int main() {
    CC3KVillain app;
    if (app.Construct(1400, 800, 1, 1))
        app.Start();
    return 0;
}
