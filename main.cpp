#define OLC_PGE_APPLICATION
#include "olcPixelGameEngine.h"
#include "GameManager.h"
#include <vector>
#include <string>
#include <map>
#include <queue>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <algorithm>

class CC3KVillain : public olc::PixelGameEngine {
    GameManager game;
    bool inMenu = true;
    int tileSize = 48;
    int viewDistance = 15; 
    enum class InputMode { MOVE, POTION, ATTACK } mode = InputMode::MOVE;
    olc::Renderable sprCover;
    bool bShowCover = true;
    olc::vf2d vCameraPos = { 0, 0 };
    std::map<char, olc::Renderable> sprAssets;
    float fTotalTime = 0.0f;
    int statsX = 1100;
    int statsY = 40;

public:
    CC3KVillain() { sAppName = "CC3K-Villain (Final Premium)"; }

private:
    static std::string wrapText(const std::string& text, size_t maxChars, size_t maxLines) {
        std::string result;
        size_t lineCount = 0;
        size_t pos = 0;

        while (pos <= text.size() && lineCount < maxLines) {
            size_t nl = text.find('\n', pos);
            std::string paragraph = (nl == std::string::npos) ? text.substr(pos) : text.substr(pos, nl - pos);

            if (paragraph.empty()) {
                if (lineCount > 0) result += '\n';
                lineCount++;
            } else {
                size_t p = 0;
                while (p < paragraph.size() && lineCount < maxLines) {
                    size_t take = std::min(maxChars, paragraph.size() - p);
                    if (p + take < paragraph.size()) {
                        size_t space = paragraph.rfind(' ', p + take);
                        if (space != std::string::npos && space > p) {
                            take = space - p;
                        }
                    }
                    if (lineCount > 0) result += '\n';
                    result += paragraph.substr(p, take);
                    lineCount++;
                    p += take;
                    while (p < paragraph.size() && paragraph[p] == ' ') p++;
                }
            }

            if (nl == std::string::npos) break;
            pos = nl + 1;
        }
        return result;
    }

    void drawRectOutlineDecal(olc::vf2d pos, olc::vf2d size, olc::Pixel col, float thickness = 1.0f) {
        FillRectDecal(pos, { size.x, thickness }, col);
        FillRectDecal({ pos.x, pos.y + size.y - thickness }, { size.x, thickness }, col);
        FillRectDecal(pos, { thickness, size.y }, col);
        FillRectDecal({ pos.x + size.x - thickness, pos.y }, { thickness, size.y }, col);
    }

    void renderStats() {
        auto p = game.getFloor().getPlayer();
        if (!p) return;
        
        // HUD Background (Decal layer so it cleanly clips map tiles at the HUD edge)
        float hudLeft = (float)(statsX - 20);
        FillRectDecal({ hudLeft, 0.0f }, { 1400.0f - hudLeft, 800.0f }, olc::Pixel(15, 15, 25));
        FillRectDecal({ hudLeft, 0.0f }, { 2.0f, 800.0f }, olc::Pixel(60, 60, 80));

        DrawStringDecal({ (float)statsX, (float)statsY }, "RACE: " + p->getName(), olc::WHITE, { 2.0f, 2.0f });
        
        // Gold Icon
        auto gIt = sprAssets.find('G');
        if (gIt != sprAssets.end() && gIt->second.Sprite() && gIt->second.Decal() && gIt->second.Sprite()->width > 0) {
            float gScale = 32.0f / (float)gIt->second.Sprite()->width;
            DrawDecal({ (float)statsX, (float)statsY + 40.0f }, gIt->second.Decal(), { gScale, gScale });
        }
        DrawStringDecal({ (float)statsX + 45.0f, (float)statsY + 48.0f }, std::to_string(p->getGold()), olc::YELLOW, { 2.0f, 2.0f });

        // Floor Number
        DrawStringDecal({ (float)statsX, (float)statsY + 95.0f }, "FLOOR: " + std::to_string(game.getFloorNumber()) + " / 5", olc::CYAN, { 2.0f, 2.0f });
        
        // HP Bar
        DrawStringDecal({ (float)statsX, (float)statsY + 140.0f }, "HP:", olc::WHITE, { 2.0f, 2.0f });
        drawRectOutlineDecal({ (float)statsX + 60.0f, (float)statsY + 140.0f }, { 220.0f, 25.0f }, olc::GREY);

        float hpPerc = 0.0f;
        std::string hpText;
        if (p->hasMaxHP() && p->getMaxHP() > 0) {
            hpPerc = std::clamp((float)p->getHP() / (float)p->getMaxHP(), 0.0f, 1.0f);
            hpText = std::to_string(p->getHP()) + " / " + std::to_string(p->getMaxHP());
        } else {
            // Vampire has no max HP cap; display bar scaled against 100 HP baseline
            hpPerc = std::clamp((float)p->getHP() / 100.0f, 0.0f, 1.0f);
            hpText = std::to_string(p->getHP()) + " (NO CAP)";
        }

        olc::Pixel hpCol = hpPerc < 0.25f ? olc::RED : (hpPerc < 0.5f ? olc::YELLOW : olc::GREEN);
        FillRectDecal({ (float)statsX + 62.0f, (float)statsY + 142.0f }, { 216.0f * hpPerc, 21.0f }, hpCol);
        DrawStringDecal({ (float)statsX + 91.0f, (float)statsY + 149.0f }, hpText, olc::BLACK, { 1.0f, 1.0f });
        DrawStringDecal({ (float)statsX + 90.0f, (float)statsY + 148.0f }, hpText, olc::WHITE, { 1.0f, 1.0f });

        DrawStringDecal({ (float)statsX, (float)statsY + 190.0f }, "ATK: " + std::to_string(p->getAtk()), olc::Pixel(255, 100, 100), { 2.0f, 2.0f });
        DrawStringDecal({ (float)statsX, (float)statsY + 220.0f }, "DEF: " + std::to_string(p->getDef()), olc::Pixel(100, 100, 255), { 2.0f, 2.0f });

        // Action Log (280px wide -> 1100..1380, fits cleanly inside 1400px window)
        DrawStringDecal({ (float)statsX, (float)statsY + 280.0f }, "ACTION LOG:", olc::YELLOW, { 1.0f, 1.0f });
        olc::Pixel logBorder = olc::DARK_GREY;
        std::string log = game.getLog();
        if (mode == InputMode::POTION) {
            log = "--- POTION MODE ---\nDIRECTIONS (WASD/QEZC) TO DRINK\nOR ESC TO CANCEL";
            logBorder = olc::RED;
        } else if (mode == InputMode::ATTACK) {
            log = "--- ATTACK MODE ---\nDIRECTIONS (WASD/QEZC) TO ATTACK\nOR ESC TO CANCEL";
            logBorder = olc::RED;
        }
        drawRectOutlineDecal({ (float)statsX, (float)statsY + 300.0f }, { 280.0f, 250.0f }, logBorder);
        std::string wrappedLog = wrapText(log, 33, 28);
        DrawStringDecal({ (float)statsX + 6.0f, (float)statsY + 306.0f }, wrappedLog, olc::WHITE, { 1.0f, 1.0f });
        
        // Controls hint
        DrawStringDecal({ (float)statsX, (float)statsY + 580.0f }, "WASD / ARROWS - MOVE", olc::GREY, { 1.0f, 1.0f });
        DrawStringDecal({ (float)statsX, (float)statsY + 600.0f }, "QEZC - DIAGONALS", olc::GREY, { 1.0f, 1.0f });
        DrawStringDecal({ (float)statsX, (float)statsY + 620.0f }, "F - ATTACK | U - POTION", olc::WHITE, { 1.0f, 1.0f });
        DrawStringDecal({ (float)statsX, (float)statsY + 640.0f }, "R - RESTART | SPACE - WAIT", olc::GREY, { 1.0f, 1.0f });
    }

public:
    bool OnUserCreate() override {
        srand((unsigned int)time(NULL));

        sprCover.Load("assets/cc3k.png");

        auto LoadM = [&](char sym, const std::string& path, bool mask = true) {
            sprAssets[sym].Load(path);
            olc::Sprite* s = sprAssets[sym].Sprite();
            olc::Decal* d = sprAssets[sym].Decal();
            if (mask && s && d && s->width > 0 && s->height > 0) {
                const int w = s->width;
                const int h = s->height;
                olc::Pixel* data = s->GetData();

                // Sample neutral gray/white checkerboard luminance range along the top border
                int bgMin = 255, bgMax = 0;
                bool foundNeutral = false;
                for (int x = 0; x < w; ++x) {
                    const olc::Pixel& p = data[x];
                    int mx = std::max({ (int)p.r, (int)p.g, (int)p.b });
                    int mn = std::min({ (int)p.r, (int)p.g, (int)p.b });
                    if (mx - mn <= 20) {
                        int lum = ((int)p.r + (int)p.g + (int)p.b) / 3;
                        bgMin = std::min(bgMin, lum);
                        bgMax = std::max(bgMax, lum);
                        foundNeutral = true;
                    }
                }
                if (!foundNeutral) {
                    int lum = ((int)data[0].r + (int)data[0].g + (int)data[0].b) / 3;
                    bgMin = bgMax = lum;
                }

                auto isBackground = [&](const olc::Pixel& p) {
                    int mx = std::max({ (int)p.r, (int)p.g, (int)p.b });
                    int mn = std::min({ (int)p.r, (int)p.g, (int)p.b });
                    if (mx - mn > 22) return false;
                    int lum = ((int)p.r + (int)p.g + (int)p.b) / 3;
                    return lum >= bgMin - 15 && lum <= bgMax + 15;
                };

                // Flood-fill only border-connected background pixels so white sprite highlights stay intact
                std::vector<uint8_t> visited((size_t)w * (size_t)h, 0);
                std::queue<int> q;
                auto tryPush = [&](int x, int y) {
                    int idx = y * w + x;
                    if (!visited[idx] && isBackground(data[idx])) {
                        visited[idx] = 1;
                        q.push(idx);
                    }
                };

                for (int x = 0; x < w; ++x) {
                    tryPush(x, 0);
                    tryPush(x, h - 1);
                }
                for (int y = 1; y < h - 1; ++y) {
                    tryPush(0, y);
                    tryPush(w - 1, y);
                }

                while (!q.empty()) {
                    int idx = q.front();
                    q.pop();
                    data[idx] = olc::BLANK;
                    int x = idx % w;
                    int y = idx / w;
                    if (x > 0)     tryPush(x - 1, y);
                    if (x + 1 < w) tryPush(x + 1, y);
                    if (y > 0)     tryPush(x, y - 1);
                    if (y + 1 < h) tryPush(x, y + 1);
                }

                d->Update();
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
        
        // Tiles (Wall/Floor don't need mask to avoid gaps; Door/Stairs have checkerboard borders)
        LoadM('.', "assets/floor.png", false);
        LoadM('#', "assets/floor.png", false); 
        LoadM('-', "assets/wall.png", false);
        LoadM('|', "assets/wall.png", false);
        LoadM('+', "assets/door.png", true);
        LoadM('\\', "assets/stairs.png", true);
        
        // Items
        LoadM('P', "assets/potion.png");
        LoadM('G', "assets/treasure.png");

        return true;
    }

    bool OnUserUpdate(float fElapsedTime) override {
        fTotalTime += fElapsedTime;

        if (inMenu) {
            Clear(olc::BLACK);
            
            // Draw Cover Image
            if (sprCover.Sprite() && sprCover.Decal() && sprCover.Sprite()->width > 0 && sprCover.Sprite()->height > 0) {
                float fScaleX = 1400.0f / (float)sprCover.Sprite()->width;
                float fScaleY = 800.0f / (float)sprCover.Sprite()->height;
                float fScale = std::min(fScaleX, fScaleY);
                olc::vf2d vPos = { (1400.0f - (float)sprCover.Sprite()->width * fScale) / 2.0f, 
                                  (800.0f - (float)sprCover.Sprite()->height * fScale) / 2.0f };
                
                if (bShowCover) {
                    DrawDecal(vPos, sprCover.Decal(), { fScale, fScale });
                    
                    float pulse = (std::sin(fTotalTime * 4.0f) * 0.5f + 0.5f);
                    DrawStringDecal({ 450, 700 }, "PRESS SPACE OR CLICK TO START", olc::PixelF(1.0f, 1.0f, 1.0f, pulse), { 2.0f, 2.0f });
                    
                    if (GetMouse(0).bPressed || GetKey(olc::Key::SPACE).bPressed || GetKey(olc::Key::ENTER).bPressed) {
                        bShowCover = false;
                    }
                    return true;
                } else {
                    DrawDecal(vPos, sprCover.Decal(), { fScale, fScale }, olc::Pixel(80, 80, 100));
                }
            } else if (bShowCover) {
                bShowCover = false;
            }

            // Menu Text
            DrawStringDecal({ 300, 80 }, "CHAMBER CRAWLER 3000", olc::YELLOW, { 3.0f, 3.0f });
            DrawStringDecal({ 450, 120 }, "VILLAIN PREMIUM EDITION", olc::RED, { 1.5f, 1.5f });
            
            // Menu Selection Box
            FillRectDecal({ 330, 180 }, { 500, 240 }, olc::Pixel(0, 0, 0, 200));
            DrawStringDecal({ 350, 200 }, "SELECT YOUR RACE:", olc::WHITE, { 2.0f, 2.0f });
            DrawStringDecal({ 350, 250 }, "1: SHADE (Default)", olc::CYAN, { 2.0f, 2.0f });
            DrawStringDecal({ 350, 280 }, "2: DROW (Strong Potions)", olc::CYAN, { 2.0f, 2.0f });
            DrawStringDecal({ 350, 310 }, "3: VAMPIRE (Gain HP on Hit)", olc::CYAN, { 2.0f, 2.0f });
            DrawStringDecal({ 350, 340 }, "4: TROLL (HP Regen)", olc::CYAN, { 2.0f, 2.0f });
            DrawStringDecal({ 350, 370 }, "5: GOBLIN (Steal Gold)", olc::CYAN, { 2.0f, 2.0f });

            DrawStringDecal({ 400, 500 }, "Press a key (1-5) to start", olc::YELLOW, { 1.0f, 1.0f });

            auto start = [&](PlayerRace race) {
                game.startGame(race);
                inMenu = false;
                mode = InputMode::MOVE;
                auto p = game.getFloor().getPlayer();
                if (p) {
                    vCameraPos = { ((float)p->getX() + 0.5f) * (float)tileSize,
                                   ((float)p->getY() + 0.5f) * (float)tileSize };
                }
            };

            if (GetKey(olc::Key::K1).bPressed) start(PlayerRace::SHADE);
            if (GetKey(olc::Key::K2).bPressed) start(PlayerRace::DROW);
            if (GetKey(olc::Key::K3).bPressed) start(PlayerRace::VAMPIRE);
            if (GetKey(olc::Key::K4).bPressed) start(PlayerRace::TROLL);
            if (GetKey(olc::Key::K5).bPressed) start(PlayerRace::GOBLIN);

            // Mouse selection
            if (GetMouse(0).bPressed) {
                int mx = GetMouseX(), my = GetMouseY();
                if (mx > 340 && mx < 800) {
                    if (my >= 245 && my < 275) start(PlayerRace::SHADE);
                    else if (my >= 275 && my < 305) start(PlayerRace::DROW);
                    else if (my >= 305 && my < 335) start(PlayerRace::VAMPIRE);
                    else if (my >= 335 && my < 365) start(PlayerRace::TROLL);
                    else if (my >= 365 && my < 400) start(PlayerRace::GOBLIN);
                }
            }
            
            return true;
        }

        if (game.isGameOver()) {
            Clear(olc::BLACK);
            if (game.isVictory()) {
                DrawStringDecal({ 340, 260 }, "VICTORY!", olc::YELLOW, { 10.0f, 10.0f });
            } else {
                DrawStringDecal({ 300, 260 }, "GAME OVER", olc::RED, { 10.0f, 10.0f });
            }
            std::string wrappedEnd = wrapText(game.getLog(), 50, 6);
            DrawStringDecal({ 300, 420 }, wrappedEnd, olc::WHITE, { 2.0f, 2.0f });
            DrawStringDecal({ 300, 580 }, "Press R to Return to Menu", olc::YELLOW, { 2.0f, 2.0f });
            if (GetKey(olc::Key::R).bPressed) {
                inMenu = true;
                bShowCover = true;
                mode = InputMode::MOVE;
            }
            return true;
        }

        auto player = game.getFloor().getPlayer();
        if (!player) return true;

        // Camera Logic (framerate-independent exponential smoothing)
        olc::vf2d vTargetPos = {
            ((float)player->getX() + 0.5f) * (float)tileSize,
            ((float)player->getY() + 0.5f) * (float)tileSize
        };
        float lerpFactor = 1.0f - std::exp(-10.0f * fElapsedTime);
        vCameraPos.x += (vTargetPos.x - vCameraPos.x) * lerpFactor;
        vCameraPos.y += (vTargetPos.y - vCameraPos.y) * lerpFactor;

        // Camera Clamping: Ensure the camera doesn't show areas outside the map (79x25)
        float mapWidth = (float)Floor::WIDTH * (float)tileSize;
        float mapHeight = (float)Floor::HEIGHT * (float)tileSize;
        float viewW = (float)(statsX - 20) / 2.0f; // 540.0f
        float viewH = 800.0f / 2.0f;               // 400.0f

        if (vCameraPos.x < viewW) vCameraPos.x = viewW;
        if (vCameraPos.y < viewH) vCameraPos.y = viewH;
        if (vCameraPos.x > mapWidth - viewW) vCameraPos.x = mapWidth - viewW;
        if (vCameraPos.y > mapHeight - viewH) vCameraPos.y = mapHeight - viewH;

        // World-to-Screen Transform
        auto WorldToScreen = [&](olc::vf2d world) {
            return olc::vf2d(world.x - vCameraPos.x + viewW, world.y - vCameraPos.y + viewH);
        };

        // Action Input (WASD, Arrows, Numpad, Diagonals)
        int dx = 0, dy = 0;
        if (GetKey(olc::Key::UP).bPressed || GetKey(olc::Key::W).bPressed || GetKey(olc::Key::NP8).bPressed) dy = -1;
        else if (GetKey(olc::Key::DOWN).bPressed || GetKey(olc::Key::S).bPressed || GetKey(olc::Key::NP2).bPressed) dy = 1;
        else if (GetKey(olc::Key::LEFT).bPressed || GetKey(olc::Key::A).bPressed || GetKey(olc::Key::NP4).bPressed) dx = -1;
        else if (GetKey(olc::Key::RIGHT).bPressed || GetKey(olc::Key::D).bPressed || GetKey(olc::Key::NP6).bPressed) dx = 1;
        else if (GetKey(olc::Key::Q).bPressed || GetKey(olc::Key::NP7).bPressed) { dx = -1; dy = -1; }
        else if (GetKey(olc::Key::E).bPressed || GetKey(olc::Key::NP9).bPressed) { dx = 1; dy = -1; }
        else if (GetKey(olc::Key::Z).bPressed || GetKey(olc::Key::NP1).bPressed) { dx = -1; dy = 1; }
        else if (GetKey(olc::Key::C).bPressed || GetKey(olc::Key::NP3).bPressed) { dx = 1; dy = 1; }

        if (dx != 0 || dy != 0) {
            if (mode == InputMode::POTION) {
                game.usePotion(dx, dy);
                mode = InputMode::MOVE;
            } else if (mode == InputMode::ATTACK) {
                game.attackEnemy(player->getX() + dx, player->getY() + dy);
                mode = InputMode::MOVE;
            } else {
                game.movePlayer(dx, dy);
            }
        }

        if (GetKey(olc::Key::R).bPressed) {
            inMenu = true;
            bShowCover = true;
            mode = InputMode::MOVE;
            return true;
        }
        if (GetKey(olc::Key::U).bPressed) mode = InputMode::POTION;
        if (GetKey(olc::Key::F).bPressed && mode != InputMode::ATTACK) mode = InputMode::ATTACK;
        if (GetKey(olc::Key::ESCAPE).bPressed) mode = InputMode::MOVE;

        // Space/Period to WAIT
        if (GetKey(olc::Key::PERIOD).bPressed || GetKey(olc::Key::SPACE).bPressed) {
            mode = InputMode::MOVE;
            game.waitTurn();
        }

        // Mouse to MOVE (Click adjacent tile inside map viewport)
        if (GetMouse(0).bPressed && GetMouseX() < statsX - 20) {
            olc::vf2d vMouseScreen = { (float)GetMouseX(), (float)GetMouseY() };
            olc::vf2d vTargetWorld = { vMouseScreen.x + vCameraPos.x - viewW, vMouseScreen.y + vCameraPos.y - viewH };
            
            int tx = (int)std::floor(vTargetWorld.x / (float)tileSize);
            int ty = (int)std::floor(vTargetWorld.y / (float)tileSize);
            
            int pdx = tx - player->getX();
            int pdy = ty - player->getY();
            
            if (std::abs(pdx) <= 1 && std::abs(pdy) <= 1 && (pdx != 0 || pdy != 0)) {
                mode = InputMode::MOVE;
                game.movePlayer(pdx, pdy);
            }
        }

        const Floor& floor = game.getFloor();
        
        // Base dungeon background
        Clear(olc::BLACK); 
        FillRectDecal({ 0.0f, 0.0f }, { (float)(statsX - 20), 800.0f }, olc::Pixel(20, 20, 30));

        // Helper to draw scaled decal
        auto DrawS = [&](olc::vf2d worldPos, char sym, olc::Pixel tint = olc::WHITE) {
            olc::vf2d sPos = WorldToScreen(worldPos);
            // Cull sprites completely outside the map viewport
            if (sPos.x >= (float)(statsX - 20) || sPos.x <= -(float)tileSize ||
                sPos.y >= 800.0f || sPos.y <= -(float)tileSize) {
                return;
            }

            auto it = sprAssets.find(sym);
            if (it != sprAssets.end()) {
                olc::Renderable& r = it->second;
                if (r.Sprite() && r.Decal() && r.Sprite()->width > 0 && r.Sprite()->height > 0) {
                    // Overlap by 0.5f to eliminate sub-pixel grid seams
                    float scaleX = ((float)tileSize + 0.5f) / (float)r.Sprite()->width;
                    float scaleY = ((float)tileSize + 0.5f) / (float)r.Sprite()->height;
                    DrawDecal(sPos, r.Decal(), { scaleX, scaleY }, tint);
                }
            }
        };

        const int px = player->getX();
        const int py = player->getY();
        const int viewDistSq = viewDistance * viewDistance;

        // 1. Draw Tiles
        for (int y = 0; y < Floor::HEIGHT; ++y) {
            int ddy = y - py;
            for (int x = 0; x < Floor::WIDTH; ++x) {
                int ddx = x - px;
                int distSq = ddx * ddx + ddy * ddy;
                if (distSq > viewDistSq) continue;

                Cell cell = floor.getCell(x, y);
                char sym = cell.getSymbol();
                if (sym == ' ') continue;
                if (cell.getType() == CellType::WALL_H || cell.getType() == CellType::WALL_V) sym = '-';
                
                float dist = std::sqrt((float)distSq);
                float alpha = std::max(0.1f, 1.0f - (dist / (float)viewDistance));
                olc::Pixel tint = olc::PixelF(alpha, alpha, alpha);
                if (cell.getType() == CellType::DOORWAY || cell.getType() == CellType::STAIRWAY) {
                    DrawS({ (float)x * tileSize, (float)y * tileSize }, '.', tint);
                }
                DrawS({ (float)x * tileSize, (float)y * tileSize }, sym, tint);
            }
        }

        // 2. Draw Items
        for (const auto& item : floor.getItems()) {
            int ddx = item->getX() - px;
            int ddy = item->getY() - py;
            if (ddx * ddx + ddy * ddy <= viewDistSq) {
                DrawS({ (float)item->getX() * tileSize, (float)item->getY() * tileSize }, item->getSymbol());
            }
        }

        // 3. Draw Enemies
        for (const auto& enemy : floor.getEnemies()) {
            if (enemy->isDead()) continue;
            int ddx = enemy->getX() - px;
            int ddy = enemy->getY() - py;
            if (ddx * ddx + ddy * ddy <= viewDistSq) {
                DrawS({ (float)enemy->getX() * tileSize, (float)enemy->getY() * tileSize }, enemy->getSymbol());
            }
        }

        // 4. Draw Player
        float pulse = (std::sin(fTotalTime * 6.0f) * 0.5f + 0.5f) * 0.5f + 0.2f; 
        olc::Pixel highlightCol = olc::PixelF(1.0f, 0.9f, 0.1f, pulse); 
        
        olc::vf2d pWorldPos = { (float)px * tileSize, (float)py * tileSize };
        FillRectDecal(WorldToScreen(pWorldPos), { (float)tileSize, (float)tileSize }, highlightCol);
        
        DrawS(pWorldPos, '@');

        // 5. Draw HUD on top of map decals so partially visible edge tiles are masked cleanly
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
