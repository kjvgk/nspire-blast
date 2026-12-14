#include <libndls.h>
#include <keys.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

// ============================================================================
// Display & Color Constants (320x240 RGB565)
// ============================================================================
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t COL_BG         = rgb565(18, 24, 38);
constexpr uint16_t COL_PANEL      = rgb565(26, 35, 54);
constexpr uint16_t COL_PANEL_DARK = rgb565(14, 19, 30);
constexpr uint16_t COL_CELL_EMPTY = rgb565(32, 43, 66);
constexpr uint16_t COL_CELL_INNER = rgb565(27, 36, 56);
constexpr uint16_t COL_BORDER     = rgb565(56, 74, 110);
constexpr uint16_t COL_TEXT       = rgb565(242, 246, 255);
constexpr uint16_t COL_TEXT_DIM   = rgb565(140, 158, 192);
constexpr uint16_t COL_GOLD       = rgb565(255, 204, 51);
constexpr uint16_t COL_CYAN       = rgb565(64, 224, 255);
constexpr uint16_t COL_DANGER     = rgb565(255, 78, 92);
constexpr uint16_t COL_SUCCESS    = rgb565(72, 232, 132);

struct BlockPalette {
    uint16_t main;
    uint16_t light;
    uint16_t dark;
};

constexpr BlockPalette PALETTES[8] = {
    {0, 0, 0}, // 0 = empty
    {rgb565(235, 64, 78),  rgb565(255, 130, 140), rgb565(165, 32, 44)},  // 1: Red
    {rgb565(245, 130, 48), rgb565(255, 185, 110), rgb565(175, 82, 20)},  // 2: Orange
    {rgb565(242, 201, 46), rgb565(255, 235, 125), rgb565(176, 138, 18)}, // 3: Yellow
    {rgb565(56, 204, 108), rgb565(125, 242, 165), rgb565(30, 138, 68)},  // 4: Green
    {rgb565(42, 198, 228), rgb565(125, 235, 255), rgb565(20, 132, 158)}, // 5: Cyan
    {rgb565(66, 124, 245), rgb565(135, 178, 255), rgb565(36, 76, 175)},  // 6: Blue
    {rgb565(168, 85, 242), rgb565(212, 155, 255), rgb565(112, 46, 175)}  // 7: Purple
};

// ============================================================================
// Crisp 5x7 Bitmap Font
// ============================================================================
struct Glyph {
    char ch;
    uint8_t cols[5];
};

constexpr Glyph FONT_5X7[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}},
    {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}},
    {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}},
    {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}},
    {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}},
    {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}},
    {'B', {0x7F,0x49,0x49,0x49,0x36}},
    {'C', {0x3E,0x41,0x41,0x41,0x22}},
    {'D', {0x7F,0x41,0x41,0x22,0x1C}},
    {'E', {0x7F,0x49,0x49,0x49,0x41}},
    {'F', {0x7F,0x09,0x09,0x09,0x01}},
    {'G', {0x3E,0x41,0x49,0x49,0x7A}},
    {'H', {0x7F,0x08,0x08,0x08,0x7F}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}},
    {'J', {0x20,0x40,0x41,0x3F,0x01}},
    {'K', {0x7F,0x08,0x14,0x22,0x41}},
    {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'M', {0x7F,0x02,0x0C,0x02,0x7F}},
    {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'O', {0x3E,0x41,0x41,0x41,0x3E}},
    {'P', {0x7F,0x09,0x09,0x09,0x06}},
    {'Q', {0x3E,0x41,0x51,0x21,0x5E}},
    {'R', {0x7F,0x09,0x19,0x29,0x46}},
    {'S', {0x46,0x49,0x49,0x49,0x31}},
    {'T', {0x01,0x01,0x7F,0x01,0x01}},
    {'U', {0x3F,0x40,0x40,0x40,0x3F}},
    {'V', {0x1F,0x20,0x40,0x20,0x1F}},
    {'W', {0x3F,0x40,0x38,0x40,0x3F}},
    {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'Y', {0x07,0x08,0x70,0x08,0x07}},
    {'Z', {0x61,0x51,0x49,0x45,0x43}},
    {':', {0x00,0x36,0x36,0x00,0x00}},
    {'!', {0x00,0x00,0x5F,0x00,0x00}},
    {'+', {0x08,0x08,0x3E,0x08,0x08}},
    {'-', {0x08,0x08,0x08,0x08,0x08}},
    {'/', {0x20,0x10,0x08,0x04,0x02}},
    {'[', {0x00,0x7F,0x41,0x41,0x00}},
    {']', {0x00,0x41,0x41,0x7F,0x00}},
    {'(', {0x00,0x1C,0x22,0x41,0x00}},
    {')', {0x00,0x41,0x22,0x1C,0x00}},
    {'.', {0x00,0x60,0x60,0x00,0x00}},
    {',', {0x00,0x50,0x30,0x00,0x00}},
    {'?', {0x02,0x01,0x51,0x09,0x06}},
    {'x', {0x44,0x28,0x10,0x28,0x44}}
};

const uint8_t* getGlyph(char c) {
    for (size_t i = 0; i < sizeof(FONT_5X7) / sizeof(FONT_5X7[0]); ++i) {
        if (FONT_5X7[i].ch == c) return FONT_5X7[i].cols;
    }
    return FONT_5X7[0].cols;
}

// ============================================================================
// Framebuffer Drawing Primitives
// ============================================================================
static uint16_t fb[SCREEN_W * SCREEN_H];

inline void putPixel(int x, int y, uint16_t color) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        fb[y * SCREEN_W + x] = color;
    }
}

void fillRect(int x, int y, int w, int h, uint16_t color) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    for (int py = y0; py < y1; ++py) {
        uint16_t* row = &fb[py * SCREEN_W];
        for (int px = x0; px < x1; ++px) {
            row[px] = color;
        }
    }
}

void drawRect(int x, int y, int w, int h, uint16_t color) {
    fillRect(x, y, w, 1, color);
    fillRect(x, y + h - 1, w, 1, color);
    fillRect(x, y, 1, h, color);
    fillRect(x + w - 1, y, 1, h, color);
}

void drawChar(int x, int y, char c, uint16_t color, int scale) {
    const uint8_t* cols = getGlyph(c);
    for (int col = 0; col < 5; ++col) {
        uint8_t bits = cols[col];
        for (int row = 0; row < 7; ++row) {
            if (bits & (1 << row)) {
                fillRect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

int textWidth(const char* str, int scale) {
    int len = static_cast<int>(strlen(str));
    if (len <= 0) return 0;
    return len * 6 * scale - scale;
}

void drawText(int x, int y, const char* str, uint16_t color, int scale = 1) {
    int cx = x;
    for (const char* p = str; *p; ++p) {
        drawChar(cx, y, *p, color, scale);
        cx += 6 * scale;
    }
}

void drawTextCentered(int centerX, int y, const char* str, uint16_t color, int scale = 1) {
    int w = textWidth(str, scale);
    drawText(centerX - w / 2, y, str, color, scale);
}

void drawBeveledBlock(int x, int y, int size, uint8_t colorIdx, bool ghost = false, bool invalid = false) {
    if (invalid) {
        fillRect(x + 1, y + 1, size - 2, size - 2, rgb565(95, 28, 36));
        drawRect(x + 1, y + 1, size - 2, size - 2, COL_DANGER);
        for (int i = 3; i < size - 3; i += 4) {
            putPixel(x + i, y + i, COL_DANGER);
            putPixel(x + size - 1 - i, y + i, COL_DANGER);
        }
        return;
    }

    const BlockPalette& pal = PALETTES[colorIdx];
    if (ghost) {
        drawRect(x + 1, y + 1, size - 2, size - 2, pal.light);
        drawRect(x + 2, y + 2, size - 4, size - 4, pal.main);
        for (int py = y + 3; py < y + size - 3; py += 2) {
            for (int px = x + 3; px < x + size - 3; px += 2) {
                putPixel(px, py, pal.main);
            }
        }
        return;
    }

    int b = size >= 18 ? 3 : 2;
    fillRect(x + 1, y + 1, size - 2, size - 2, pal.main);
    // Top & left highlight
    fillRect(x + 1, y + 1, size - 2, b, pal.light);
    fillRect(x + 1, y + 1, b, size - 2, pal.light);
    // Bottom & right shadow
    fillRect(x + 1, y + size - 1 - b, size - 2, b, pal.dark);
    fillRect(x + size - 1 - b, y + 1, b, size - 2, pal.dark);
    // Inner face
    fillRect(x + 1 + b, y + 1 + b, size - 2 - 2 * b, size - 2 - 2 * b, pal.main);
}

// ============================================================================
// Piece Definitions (Canonical 33-Shape Pool)
// ============================================================================
struct CellOffset {
    int8_t dx;
    int8_t dy;
};

struct PieceDef {
    uint8_t count;
    uint8_t w;
    uint8_t h;
    uint8_t weight;
    CellOffset cells[9];
};

constexpr PieceDef PIECE_POOL[] = {
    // 1x1 Single
    {1, 1, 1, 3, {{0,0}}},
    // 1x2 & 2x1 Dominoes
    {2, 2, 1, 5, {{0,0},{1,0}}},
    {2, 1, 2, 5, {{0,0},{0,1}}},
    // 1x3 & 3x1 Bars
    {3, 3, 1, 6, {{0,0},{1,0},{2,0}}},
    {3, 1, 3, 6, {{0,0},{0,1},{0,2}}},
    // 2x2 Small L-Trominoes (4 rotations)
    {3, 2, 2, 5, {{0,0},{1,0},{0,1}}},
    {3, 2, 2, 5, {{0,0},{1,0},{1,1}}},
    {3, 2, 2, 5, {{0,0},{0,1},{1,1}}},
    {3, 2, 2, 5, {{1,0},{0,1},{1,1}}},
    // 1x4 & 4x1 Bars
    {4, 4, 1, 5, {{0,0},{1,0},{2,0},{3,0}}},
    {4, 1, 4, 5, {{0,0},{0,1},{0,2},{0,3}}},
    // 2x2 Square
    {4, 2, 2, 7, {{0,0},{1,0},{0,1},{1,1}}},
    // T-Tetrominoes (4 rotations)
    {4, 3, 2, 4, {{0,0},{1,0},{2,0},{1,1}}},
    {4, 3, 2, 4, {{1,0},{0,1},{1,1},{2,1}}},
    {4, 2, 3, 4, {{0,0},{0,1},{1,1},{0,2}}},
    {4, 2, 3, 4, {{1,0},{0,1},{1,1},{1,2}}},
    // L & J Tetrominoes (8 orientations)
    {4, 2, 3, 4, {{0,0},{0,1},{0,2},{1,2}}},
    {4, 2, 3, 4, {{1,0},{1,1},{0,2},{1,2}}},
    {4, 2, 3, 4, {{0,0},{1,0},{0,1},{0,2}}},
    {4, 2, 3, 4, {{0,0},{1,0},{1,1},{1,2}}},
    {4, 3, 2, 4, {{0,0},{1,0},{2,0},{0,1}}},
    {4, 3, 2, 4, {{0,0},{1,0},{2,0},{2,1}}},
    {4, 3, 2, 4, {{0,0},{0,1},{1,1},{2,1}}},
    {4, 3, 2, 4, {{2,0},{0,1},{1,1},{2,1}}},
    // S & Z Tetrominoes (4 orientations)
    {4, 3, 2, 4, {{1,0},{2,0},{0,1},{1,1}}},
    {4, 3, 2, 4, {{0,0},{1,0},{1,1},{2,1}}},
    {4, 2, 3, 4, {{0,0},{0,1},{1,1},{1,2}}},
    {4, 2, 3, 4, {{1,0},{0,1},{1,1},{0,2}}},
    // 1x5 & 5x1 Bars
    {5, 5, 1, 3, {{0,0},{1,0},{2,0},{3,0},{4,0}}},
    {5, 1, 5, 3, {{0,0},{0,1},{0,2},{0,3},{0,4}}},
    // 2x3 & 3x2 Rectangles
    {6, 3, 2, 4, {{0,0},{1,0},{2,0},{0,1},{1,1},{2,1}}},
    {6, 2, 3, 4, {{0,0},{1,0},{0,1},{1,1},{0,2},{1,2}}},
    // 3x3 Big Square
    {9, 3, 3, 3, {{0,0},{1,0},{2,0},{0,1},{1,1},{2,1},{0,2},{1,2},{2,2}}},
    // 3x3 Big L-Corners (4 orientations)
    {5, 3, 3, 3, {{0,0},{1,0},{2,0},{0,1},{0,2}}},
    {5, 3, 3, 3, {{0,0},{1,0},{2,0},{2,1},{2,2}}},
    {5, 3, 3, 3, {{0,0},{0,1},{0,2},{1,2},{2,2}}},
    {5, 3, 3, 3, {{2,0},{2,1},{0,2},{1,2},{2,2}}},
    // Diagonal 2 & 3 Blocks
    {2, 2, 2, 3, {{0,0},{1,1}}},
    {2, 2, 2, 3, {{1,0},{0,1}}},
    {3, 3, 3, 2, {{0,0},{1,1},{2,2}}},
    {3, 3, 3, 2, {{2,0},{1,1},{0,2}}}
};

constexpr int NUM_PIECES = static_cast<int>(sizeof(PIECE_POOL) / sizeof(PIECE_POOL[0]));

struct TraySlot {
    bool active;
    uint8_t pieceIdx;
    uint8_t colorIdx;
};

// ============================================================================
// Visual Effects: Shatter Particles & Floating Callouts
// ============================================================================
struct Particle {
    float x, y;
    float vx, vy;
    uint16_t color;
    int life;
};

struct FloatingBanner {
    char text[24];
    float x, y;
    uint16_t color;
    int life;
    int scale;
};

constexpr int MAX_PARTICLES = 160;
constexpr int MAX_BANNERS   = 8;

// ============================================================================
// Persistent Save Data
// ============================================================================
struct SaveData {
    uint32_t magic;
    int bestScore;
    bool hasActiveRun;
    uint8_t board[8][8];
    TraySlot tray[3];
    int score;
    int combo;
    int turnsSinceClear;
    int linesCleared;
    int maxCombo;
    bool secondChanceUsed;
};

constexpr uint32_t SAVE_MAGIC = 0x424C4B32; // "BLK2"

// ============================================================================
// Game Engine State
// ============================================================================
enum class GameState {
    PLAYING,
    SECOND_CHANCE_PROMPT,
    GAME_OVER
};

class BlockBlastGame {
public:
    explicit BlockBlastGame(const char* exePath) {
        buildSavePath(exePath);
        resetRun(true);
        loadState();
    }

    void run() {
        while (running) {
            handleInput();
            updateEffects();
            render();
            lcd_blit(fb, SCR_320x240_565);
            msleep(16);
        }
    }

private:
    char savePath[256];
    bool running = true;

    uint8_t board[8][8];
    TraySlot tray[3];
    int selectedSlot = 0;
    int cursorX = 3;
    int cursorY = 3;

    int score = 0;
    int bestScore = 0;
    int combo = 0;
    int turnsSinceClear = 0;
    int linesCleared = 0;
    int maxCombo = 0;
    bool secondChanceUsed = false;

    GameState state = GameState::PLAYING;
    int promptChoice = 0; // 0 = Revive, 1 = End Run

    // Effects
    Particle particles[MAX_PARTICLES];
    FloatingBanner banners[MAX_BANNERS];
    int shakeFrames = 0;
    int frameCount = 0;

    // Input edge/repeat tracking
    bool prev1 = false, prev2 = false, prev3 = false, prevTab = false;
    bool prevAction = false, prevEsc = false, prevR = false;
    bool prevY = false, prevN = false;
    int holdUp = 0, holdDown = 0, holdLeft = 0, holdRight = 0;

    void buildSavePath(const char* exePath) {
        std::strncpy(savePath, exePath, sizeof(savePath) - 1);
        savePath[sizeof(savePath) - 1] = '\0';
        char* slash = std::strrchr(savePath, '/');
        if (slash) {
            *(slash + 1) = '\0';
            std::strncat(savePath, "blockblast_save.tns", sizeof(savePath) - std::strlen(savePath) - 1);
        } else {
            std::strcpy(savePath, "/documents/blockblast_save.tns");
        }
    }

    void saveState(bool includeRun) {
        SaveData data{};
        data.magic = SAVE_MAGIC;
        data.bestScore = bestScore;
        data.hasActiveRun = includeRun && (state == GameState::PLAYING);
        std::memcpy(data.board, board, sizeof(board));
        std::memcpy(data.tray, tray, sizeof(tray));
        data.score = score;
        data.combo = combo;
        data.turnsSinceClear = turnsSinceClear;
        data.linesCleared = linesCleared;
        data.maxCombo = maxCombo;
        data.secondChanceUsed = secondChanceUsed;

        FILE* f = std::fopen(savePath, "wb");
        if (f) {
            std::fwrite(&data, sizeof(data), 1, f);
            std::fclose(f);
        }
    }

    void loadState() {
        FILE* f = std::fopen(savePath, "rb");
        if (!f) return;
        SaveData data{};
        size_t read = std::fread(&data, sizeof(data), 1, f);
        std::fclose(f);

        if (read == 1 && data.magic == SAVE_MAGIC) {
            bestScore = data.bestScore;
            if (data.hasActiveRun) {
                std::memcpy(board, data.board, sizeof(board));
                std::memcpy(tray, data.tray, sizeof(tray));
                score = data.score;
                combo = data.combo;
                turnsSinceClear = data.turnsSinceClear;
                linesCleared = data.linesCleared;
                maxCombo = data.maxCombo;
                secondChanceUsed = data.secondChanceUsed;
                state = GameState::PLAYING;
                selectFirstAvailableSlot();
                clampCursor();
                addBanner("RESUMED RUN!", 108, 125, COL_CYAN, 1);
            }
        }
    }

    void resetRun(bool clearEffects) {
        std::memset(board, 0, sizeof(board));
        score = 0;
        combo = 0;
        turnsSinceClear = 0;
        linesCleared = 0;
        maxCombo = 0;
        secondChanceUsed = false;
        state = GameState::PLAYING;
        promptChoice = 0;

        if (clearEffects) {
            std::memset(particles, 0, sizeof(particles));
            std::memset(banners, 0, sizeof(banners));
        }

        dealTray();
        selectedSlot = 0;
        cursorX = 3;
        cursorY = 3;
        clampCursor();
    }

    // ------------------------------------------------------------------------
    // Board & Piece Simulation Helpers
    // ------------------------------------------------------------------------
    bool canPlaceOn(const uint8_t grid[8][8], int pieceIdx, int gx, int gy) const {
        const PieceDef& p = PIECE_POOL[pieceIdx];
        for (int i = 0; i < p.count; ++i) {
            int x = gx + p.cells[i].dx;
            int y = gy + p.cells[i].dy;
            if (x < 0 || x >= 8 || y < 0 || y >= 8) return false;
            if (grid[y][x] != 0) return false;
        }
        return true;
    }

    bool canPieceFitAnywhere(const uint8_t grid[8][8], int pieceIdx) const {
        const PieceDef& p = PIECE_POOL[pieceIdx];
        for (int y = 0; y <= 8 - p.h; ++y) {
            for (int x = 0; x <= 8 - p.w; ++x) {
                if (canPlaceOn(grid, pieceIdx, x, y)) return true;
            }
        }
        return false;
    }

    void simulatePlaceAndClear(uint8_t grid[8][8], int pieceIdx, int gx, int gy, uint8_t colorIdx) const {
        const PieceDef& p = PIECE_POOL[pieceIdx];
        for (int i = 0; i < p.count; ++i) {
            grid[gy + p.cells[i].dy][gx + p.cells[i].dx] = colorIdx;
        }
        bool fullRow[8] = {};
        bool fullCol[8] = {};
        for (int r = 0; r < 8; ++r) {
            bool ok = true;
            for (int c = 0; c < 8; ++c) if (grid[r][c] == 0) { ok = false; break; }
            fullRow[r] = ok;
        }
        for (int c = 0; c < 8; ++c) {
            bool ok = true;
            for (int r = 0; r < 8; ++r) if (grid[r][c] == 0) { ok = false; break; }
            fullCol[c] = ok;
        }
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                if (fullRow[r] || fullCol[c]) grid[r][c] = 0;
            }
        }
    }

    // Verify if a 3-piece tray has at least one valid sequential placement order
    bool isTraySolvable(const TraySlot candidate[3]) const {
        constexpr int PERMS[6][3] = {
            {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
        };
        for (int p = 0; p < 6; ++p) {
            uint8_t g1[8][8];
            std::memcpy(g1, board, sizeof(board));
            int i0 = PERMS[p][0], i1 = PERMS[p][1], i2 = PERMS[p][2];
            const PieceDef& d0 = PIECE_POOL[candidate[i0].pieceIdx];
            const PieceDef& d1 = PIECE_POOL[candidate[i1].pieceIdx];

            for (int y0 = 0; y0 <= 8 - d0.h; ++y0) {
                for (int x0 = 0; x0 <= 8 - d0.w; ++x0) {
                    if (!canPlaceOn(g1, candidate[i0].pieceIdx, x0, y0)) continue;
                    uint8_t g2[8][8];
                    std::memcpy(g2, g1, sizeof(g1));
                    simulatePlaceAndClear(g2, candidate[i0].pieceIdx, x0, y0, 1);

                    for (int y1 = 0; y1 <= 8 - d1.h; ++y1) {
                        for (int x1 = 0; x1 <= 8 - d1.w; ++x1) {
                            if (!canPlaceOn(g2, candidate[i1].pieceIdx, x1, y1)) continue;
                            uint8_t g3[8][8];
                            std::memcpy(g3, g2, sizeof(g2));
                            simulatePlaceAndClear(g3, candidate[i1].pieceIdx, x1, y1, 1);

                            if (canPieceFitAnywhere(g3, candidate[i2].pieceIdx)) {
                                return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    uint8_t pickWeightedPiece(bool preferCompact) const {
        int totalWeight = 0;
        for (int i = 0; i < NUM_PIECES; ++i) {
            int w = PIECE_POOL[i].weight;
            if (preferCompact && PIECE_POOL[i].count <= 3) w *= 4;
            totalWeight += w;
        }
        int roll = std::rand() % totalWeight;
        int acc = 0;
        for (int i = 0; i < NUM_PIECES; ++i) {
            int w = PIECE_POOL[i].weight;
            if (preferCompact && PIECE_POOL[i].count <= 3) w *= 4;
            acc += w;
            if (roll < acc) return static_cast<uint8_t>(i);
        }
        return 0;
    }

    void dealTray() {
        TraySlot candidate[3];
        for (int attempt = 0; attempt < 25; ++attempt) {
            bool compact = (attempt >= 12);
            for (int s = 0; s < 3; ++s) {
                candidate[s].active = true;
                candidate[s].pieceIdx = pickWeightedPiece(compact);
                candidate[s].colorIdx = static_cast<uint8_t>(1 + (std::rand() % 7));
            }
            if (isTraySolvable(candidate)) {
                std::memcpy(tray, candidate, sizeof(tray));
                return;
            }
        }
        std::memcpy(tray, candidate, sizeof(tray));
    }

    bool anyMoveLeft() const {
        for (int s = 0; s < 3; ++s) {
            if (tray[s].active && canPieceFitAnywhere(board, tray[s].pieceIdx)) {
                return true;
            }
        }
        return false;
    }

    void selectFirstAvailableSlot() {
        for (int s = 0; s < 3; ++s) {
            if (tray[s].active) {
                selectedSlot = s;
                return;
            }
        }
    }

    void cycleSlot() {
        for (int step = 1; step <= 3; ++step) {
            int next = (selectedSlot + step) % 3;
            if (tray[next].active) {
                selectedSlot = next;
                clampCursor();
                return;
            }
        }
    }

    void clampCursor() {
        if (!tray[selectedSlot].active) return;
        const PieceDef& p = PIECE_POOL[tray[selectedSlot].pieceIdx];
        if (cursorX > 8 - p.w) cursorX = 8 - p.w;
        if (cursorY > 8 - p.h) cursorY = 8 - p.h;
        if (cursorX < 0) cursorX = 0;
        if (cursorY < 0) cursorY = 0;
    }

    // ------------------------------------------------------------------------
    // Placement, Line Clears, Scoring & Second Chance
    // ------------------------------------------------------------------------
    void placeSelectedPiece() {
        if (!tray[selectedSlot].active) return;
        uint8_t pIdx = tray[selectedSlot].pieceIdx;
        uint8_t cIdx = tray[selectedSlot].colorIdx;
        if (!canPlaceOn(board, pIdx, cursorX, cursorY)) return;

        const PieceDef& p = PIECE_POOL[pIdx];
        for (int i = 0; i < p.count; ++i) {
            board[cursorY + p.cells[i].dy][cursorX + p.cells[i].dx] = cIdx;
        }
        tray[selectedSlot].active = false;

        // Placement base points (+1 per cell)
        int gained = p.count;
        turnsSinceClear++;

        // Detect full rows & columns
        bool fullRow[8] = {};
        bool fullCol[8] = {};
        int lines = 0;

        for (int r = 0; r < 8; ++r) {
            bool ok = true;
            for (int c = 0; c < 8; ++c) if (board[r][c] == 0) { ok = false; break; }
            if (ok) { fullRow[r] = true; lines++; }
        }
        for (int c = 0; c < 8; ++c) {
            bool ok = true;
            for (int r = 0; r < 8; ++r) if (board[r][c] == 0) { ok = false; break; }
            if (ok) { fullCol[c] = true; lines++; }
        }

        if (lines > 0) {
            // Update 3-turn combo streak
            if (combo == 0 || turnsSinceClear <= 3) {
                combo++;
            } else {
                combo = 1;
            }
            turnsSinceClear = 0;
            linesCleared += lines;
            if (combo > maxCombo) maxCombo = combo;

            // Spawn shatter particles & clear blocks
            for (int r = 0; r < 8; ++r) {
                for (int c = 0; c < 8; ++c) {
                    if (fullRow[r] || fullCol[c]) {
                        spawnCellShatter(c, r, board[r][c]);
                        board[r][c] = 0;
                    }
                }
            }

            // Exponential multi-line points * combo multiplier
            int baseLinePts = 0;
            if (lines == 1) baseLinePts = 10;
            else if (lines == 2) baseLinePts = 30;
            else if (lines == 3) baseLinePts = 60;
            else if (lines == 4) baseLinePts = 100;
            else if (lines == 5) baseLinePts = 150;
            else baseLinePts = 210 + (lines - 6) * 70;

            int lineBonus = baseLinePts * combo;
            gained += lineBonus;

            // Check All-Clear
            bool boardEmpty = true;
            for (int r = 0; r < 8 && boardEmpty; ++r) {
                for (int c = 0; c < 8; ++c) {
                    if (board[r][c] != 0) { boardEmpty = false; break; }
                }
            }

            if (boardEmpty) {
                int allClearBonus = 300 * combo;
                gained += allClearBonus;
                shakeFrames = 14;
                addBanner("ALL CLEAR!", 108, 95, COL_GOLD, 2);
            } else if (lines >= 2) {
                shakeFrames = 6 + lines * 2;
            }

            // Callout banners
            char ptsText[24];
            std::snprintf(ptsText, sizeof(ptsText), "+%d", gained);
            addBanner(ptsText, 12 + cursorX * 24 + 12, 38 + cursorY * 24, COL_TEXT, 1);

            if (lines >= 5 || combo >= 5) {
                addBanner("UNBELIEVABLE!", 108, 118, COL_GOLD, 1);
            } else if (lines == 4 || combo == 4) {
                addBanner("AMAZING!", 108, 118, COL_CYAN, 1);
            } else if (lines == 3 || combo == 3) {
                addBanner("GREAT!", 108, 118, COL_SUCCESS, 1);
            } else if (lines == 2 || combo >= 2) {
                char comboText[24];
                std::snprintf(comboText, sizeof(comboText), "COMBO x%d!", combo);
                addBanner(comboText, 108, 118, COL_GOLD, 1);
            }
        } else {
            // Reset combo if 3 placements passed without a clear
            if (turnsSinceClear >= 3) {
                combo = 0;
            }
            char ptsText[16];
            std::snprintf(ptsText, sizeof(ptsText), "+%d", gained);
            addBanner(ptsText, 12 + cursorX * 24 + 12, 38 + cursorY * 24, COL_TEXT_DIM, 1);
        }

        score += gained;
        if (score > bestScore) bestScore = score;

        // Deal new 3-piece tray if all 3 are used
        if (!tray[0].active && !tray[1].active && !tray[2].active) {
            dealTray();
        }
        selectFirstAvailableSlot();
        clampCursor();

        // Check Game Over / Second Chance
        if (!anyMoveLeft()) {
            if (!secondChanceUsed) {
                state = GameState::SECOND_CHANCE_PROMPT;
                promptChoice = 0;
            } else {
                triggerGameOver();
            }
        }
    }

    void triggerSecondChance() {
        secondChanceUsed = true;
        state = GameState::PLAYING;

        // Default center 3x3 clear (cols 2..4, rows 2..4)
        int clearX = 2;
        int clearY = 2;

        // Verify at least one remaining tray piece fits after clearing center 3x3;
        // if an oversized bar (e.g. 1x5) is the only piece left, shift the 3x3 window
        // so at least one remaining piece is guaranteed playable.
        auto fitsAfterClear = [&](int cx, int cy) {
            uint8_t temp[8][8];
            std::memcpy(temp, board, sizeof(board));
            for (int r = cy; r < cy + 3; ++r) {
                for (int c = cx; c < cx + 3; ++c) {
                    temp[r][c] = 0;
                }
            }
            for (int s = 0; s < 3; ++s) {
                if (tray[s].active && canPieceFitAnywhere(temp, tray[s].pieceIdx)) return true;
            }
            return false;
        };

        if (!fitsAfterClear(clearX, clearY)) {
            bool found = false;
            for (int r = 0; r <= 5 && !found; ++r) {
                for (int c = 0; c <= 5 && !found; ++c) {
                    if (fitsAfterClear(c, r)) {
                        clearX = c;
                        clearY = r;
                        found = true;
                    }
                }
            }
        }

        for (int r = clearY; r < clearY + 3; ++r) {
            for (int c = clearX; c < clearX + 3; ++c) {
                uint8_t col = board[r][c] ? board[r][c] : static_cast<uint8_t>(5);
                spawnCellShatter(c, r, col);
                board[r][c] = 0;
            }
        }

        shakeFrames = 14;
        addBanner("SECOND CHANCE!", 108, 120, COL_CYAN, 1);
        selectFirstAvailableSlot();
        clampCursor();

        if (!anyMoveLeft()) {
            triggerGameOver();
        }
    }

    void triggerGameOver() {
        state = GameState::GAME_OVER;
        if (score > bestScore) bestScore = score;
        saveState(false); // Persist bestScore, clear mid-run resume
    }

    // ------------------------------------------------------------------------
    // Effects Helpers
    // ------------------------------------------------------------------------
    void spawnCellShatter(int gx, int gy, uint8_t colorIdx) {
        if (colorIdx == 0 || colorIdx > 7) colorIdx = 1;
        const BlockPalette& pal = PALETTES[colorIdx];
        float cx = 12.0f + gx * 24.0f + 12.0f;
        float cy = 38.0f + gy * 24.0f + 12.0f;

        for (int k = 0; k < 4; ++k) {
            for (int i = 0; i < MAX_PARTICLES; ++i) {
                if (particles[i].life <= 0) {
                    particles[i].x = cx + ((k & 1) ? 5.0f : -5.0f);
                    particles[i].y = cy + ((k & 2) ? 5.0f : -5.0f);
                    particles[i].vx = ((std::rand() % 60) - 30) * 0.12f;
                    particles[i].vy = -1.5f - (std::rand() % 25) * 0.12f;
                    particles[i].color = (k % 2 == 0) ? pal.light : pal.main;
                    particles[i].life = 18 + (std::rand() % 10);
                    break;
                }
            }
        }
    }

    void addBanner(const char* text, int x, int y, uint16_t color, int scale) {
        for (int i = 0; i < MAX_BANNERS; ++i) {
            if (banners[i].life <= 0) {
                std::strncpy(banners[i].text, text, sizeof(banners[i].text) - 1);
                banners[i].text[sizeof(banners[i].text) - 1] = '\0';
                banners[i].x = static_cast<float>(x);
                banners[i].y = static_cast<float>(y);
                banners[i].color = color;
                banners[i].life = 36;
                banners[i].scale = scale;
                return;
            }
        }
    }

    void updateEffects() {
        frameCount++;
        if (shakeFrames > 0) shakeFrames--;

        for (int i = 0; i < MAX_PARTICLES; ++i) {
            if (particles[i].life > 0) {
                particles[i].x += particles[i].vx;
                particles[i].y += particles[i].vy;
                particles[i].vy += 0.25f;
                particles[i].life--;
            }
        }

        for (int i = 0; i < MAX_BANNERS; ++i) {
            if (banners[i].life > 0) {
                banners[i].y -= 0.45f;
                banners[i].life--;
            }
        }
    }

    // ------------------------------------------------------------------------
    // Keypad Input with Smooth D-Pad Acceleration
    // ------------------------------------------------------------------------
    bool checkRepeat(bool pressed, int& holdCounter) {
        if (!pressed) {
            holdCounter = 0;
            return false;
        }
        holdCounter++;
        if (holdCounter == 1) return true;
        // 10 frames (~160ms) initial delay, then every 3 frames (~48ms)
        if (holdCounter > 10 && ((holdCounter - 10) % 3 == 0)) return true;
        return false;
    }

    void handleInput() {
        bool kEsc    = isKeyPressed(KEY_NSPIRE_ESC);
        bool kAction = isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK) || isKeyPressed(KEY_NSPIRE_SPACE);
        bool kUp     = isKeyPressed(KEY_NSPIRE_UP);
        bool kDown   = isKeyPressed(KEY_NSPIRE_DOWN);
        bool kLeft   = isKeyPressed(KEY_NSPIRE_LEFT);
        bool kRight  = isKeyPressed(KEY_NSPIRE_RIGHT);

        if (kEsc && !prevEsc) {
            saveState(true);
            running = false;
            return;
        }

        if (state == GameState::PLAYING) {
            bool k1   = isKeyPressed(KEY_NSPIRE_1);
            bool k2   = isKeyPressed(KEY_NSPIRE_2);
            bool k3   = isKeyPressed(KEY_NSPIRE_3);
            bool kTab = isKeyPressed(KEY_NSPIRE_TAB);

            if (k1 && !prev1 && tray[0].active) { selectedSlot = 0; clampCursor(); }
            if (k2 && !prev2 && tray[1].active) { selectedSlot = 1; clampCursor(); }
            if (k3 && !prev3 && tray[2].active) { selectedSlot = 2; clampCursor(); }
            if (kTab && !prevTab) { cycleSlot(); }

            if (checkRepeat(kUp, holdUp))       { cursorY--; clampCursor(); }
            if (checkRepeat(kDown, holdDown))   { cursorY++; clampCursor(); }
            if (checkRepeat(kLeft, holdLeft))   { cursorX--; clampCursor(); }
            if (checkRepeat(kRight, holdRight)) { cursorX++; clampCursor(); }

            if (kAction && !prevAction) {
                placeSelectedPiece();
            }

            prev1 = k1; prev2 = k2; prev3 = k3; prevTab = kTab;
        } else if (state == GameState::SECOND_CHANCE_PROMPT) {
            bool kY = isKeyPressed(KEY_NSPIRE_Y);
            bool kN = isKeyPressed(KEY_NSPIRE_N);

            if (checkRepeat(kLeft, holdLeft) || checkRepeat(kRight, holdRight)) {
                promptChoice = 1 - promptChoice;
            }
            if (kY && !prevY) {
                triggerSecondChance();
            } else if (kN && !prevN) {
                triggerGameOver();
            } else if (kAction && !prevAction) {
                if (promptChoice == 0) triggerSecondChance();
                else triggerGameOver();
            }

            prevY = kY; prevN = kN;
        } else if (state == GameState::GAME_OVER) {
            bool kR = isKeyPressed(KEY_NSPIRE_R);
            if ((kAction && !prevAction) || (kR && !prevR)) {
                resetRun(true);
            }
            prevR = kR;
        }

        prevAction = kAction;
        prevEsc = kEsc;
    }

    // ------------------------------------------------------------------------
    // Rendering (Landscape 320x240)
    // ------------------------------------------------------------------------
    void render() {
        fillRect(0, 0, SCREEN_W, SCREEN_H, COL_BG);

        int shakeX = 0, shakeY = 0;
        if (shakeFrames > 0) {
            shakeX = (std::rand() % 5) - 2;
            shakeY = (std::rand() % 5) - 2;
        }

        renderHUD();
        renderBoard(shakeX, shakeY);
        renderTray();
        renderParticlesAndBanners();

        if (state == GameState::SECOND_CHANCE_PROMPT) {
            renderSecondChanceModal();
        } else if (state == GameState::GAME_OVER) {
            renderGameOverModal();
        }
    }

    void renderHUD() {
        fillRect(8, 4, 304, 28, COL_PANEL);
        drawRect(8, 4, 304, 28, COL_BORDER);

        char buf[32];

        // Score
        drawText(16, 8, "SCORE", COL_TEXT_DIM, 1);
        std::snprintf(buf, sizeof(buf), "%d", score);
        drawText(16, 18, buf, COL_TEXT, 1);

        // Best
        drawText(104, 8, "BEST", COL_TEXT_DIM, 1);
        std::snprintf(buf, sizeof(buf), "%d", bestScore);
        drawText(104, 18, buf, COL_GOLD, 1);

        // Combo & 3-turn streak pips
        if (combo > 0) {
            std::snprintf(buf, sizeof(buf), "COMBO x%d", combo);
            drawText(196, 8, buf, COL_CYAN, 1);
            int pipsLeft = 3 - turnsSinceClear;
            for (int i = 0; i < 3; ++i) {
                uint16_t pipCol = (i < pipsLeft) ? COL_GOLD : COL_CELL_EMPTY;
                fillRect(196 + i * 16, 20, 12, 5, pipCol);
            }
        } else {
            drawText(196, 8, "COMBO", COL_TEXT_DIM, 1);
            drawText(196, 18, "READY", COL_TEXT_DIM, 1);
        }

        // Exit hint
        drawText(272, 13, "[ESC]", COL_TEXT_DIM, 1);
    }

    void renderBoard(int shakeX, int shakeY) {
        constexpr int BX = 12;
        constexpr int BY = 38;
        constexpr int CELL = 24;

        int ox = BX + shakeX;
        int oy = BY + shakeY;

        // Board outer frame (pulses gold/cyan when combo is active)
        uint16_t frameCol = COL_BORDER;
        if (combo > 0) {
            frameCol = ((frameCount / 8) % 2 == 0) ? COL_GOLD : COL_CYAN;
        }
        fillRect(ox - 2, oy - 2, 8 * CELL + 4, 8 * CELL + 4, COL_PANEL_DARK);
        drawRect(ox - 2, oy - 2, 8 * CELL + 4, 8 * CELL + 4, frameCol);

        // Pre-compute ghost placement & predicted line clears
        bool validGhost = false;
        bool willClearRow[8] = {};
        bool willClearCol[8] = {};

        if (state == GameState::PLAYING && tray[selectedSlot].active) {
            uint8_t pIdx = tray[selectedSlot].pieceIdx;
            validGhost = canPlaceOn(board, pIdx, cursorX, cursorY);
            if (validGhost) {
                uint8_t temp[8][8];
                std::memcpy(temp, board, sizeof(board));
                const PieceDef& p = PIECE_POOL[pIdx];
                for (int i = 0; i < p.count; ++i) {
                    temp[cursorY + p.cells[i].dy][cursorX + p.cells[i].dx] = tray[selectedSlot].colorIdx;
                }
                for (int r = 0; r < 8; ++r) {
                    bool ok = true;
                    for (int c = 0; c < 8; ++c) if (temp[r][c] == 0) { ok = false; break; }
                    willClearRow[r] = ok;
                }
                for (int c = 0; c < 8; ++c) {
                    bool ok = true;
                    for (int r = 0; r < 8; ++r) if (temp[r][c] == 0) { ok = false; break; }
                    willClearCol[c] = ok;
                }
            }
        }

        // Draw cells
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                int cx = ox + c * CELL;
                int cy = oy + r * CELL;
                uint8_t val = board[r][c];
                if (val == 0) {
                    fillRect(cx + 1, cy + 1, CELL - 2, CELL - 2, COL_CELL_EMPTY);
                    fillRect(cx + 3, cy + 3, CELL - 6, CELL - 6, COL_CELL_INNER);
                } else {
                    drawBeveledBlock(cx, cy, CELL, val, false, false);
                }

                // Highlight rows/columns about to clear
                if (validGhost && (willClearRow[r] || willClearCol[c])) {
                    uint16_t hl = ((frameCount / 5) % 2 == 0) ? COL_GOLD : COL_TEXT;
                    drawRect(cx + 1, cy + 1, CELL - 2, CELL - 2, hl);
                    drawRect(cx + 2, cy + 2, CELL - 4, CELL - 4, hl);
                }
            }
        }

        // Draw active ghost piece
        if (state == GameState::PLAYING && tray[selectedSlot].active) {
            const PieceDef& p = PIECE_POOL[tray[selectedSlot].pieceIdx];
            for (int i = 0; i < p.count; ++i) {
                int gx = cursorX + p.cells[i].dx;
                int gy = cursorY + p.cells[i].dy;
                if (gx >= 0 && gx < 8 && gy >= 0 && gy < 8) {
                    drawBeveledBlock(ox + gx * CELL, oy + gy * CELL, CELL,
                                     tray[selectedSlot].colorIdx, validGhost, !validGhost);
                }
            }
        }
    }

    void renderTray() {
        constexpr int TX = 214;
        constexpr int TY = 38;
        constexpr int TW = 98;
        constexpr int SLOT_H = 62;
        constexpr int GAP = 5;
        constexpr int MINI_CELL = 11;

        for (int s = 0; s < 3; ++s) {
            int sy = TY + s * (SLOT_H + GAP);
            bool isSelected = (state == GameState::PLAYING && s == selectedSlot && tray[s].active);

            fillRect(TX, sy, TW, SLOT_H, COL_PANEL);
            drawRect(TX, sy, TW, SLOT_H, isSelected ? COL_CYAN : COL_BORDER);
            if (isSelected) {
                drawRect(TX + 1, sy + 1, TW - 2, SLOT_H - 2, COL_CYAN);
            }

            // Slot shortcut key badge [1], [2], [3]
            char badge[4];
            std::snprintf(badge, sizeof(badge), "%d", s + 1);
            drawText(TX + 5, sy + 5, badge, isSelected ? COL_CYAN : COL_TEXT_DIM, 1);

            if (tray[s].active) {
                const PieceDef& p = PIECE_POOL[tray[s].pieceIdx];
                int pw = p.w * MINI_CELL;
                int ph = p.h * MINI_CELL;
                int px0 = TX + (TW - pw) / 2 + 4;
                int py0 = sy + (SLOT_H - ph) / 2;

                for (int i = 0; i < p.count; ++i) {
                    drawBeveledBlock(px0 + p.cells[i].dx * MINI_CELL,
                                     py0 + p.cells[i].dy * MINI_CELL,
                                     MINI_CELL, tray[s].colorIdx, false, false);
                }
            }
        }
    }

    void renderParticlesAndBanners() {
        for (int i = 0; i < MAX_PARTICLES; ++i) {
            if (particles[i].life > 0) {
                int sz = particles[i].life > 12 ? 4 : 2;
                fillRect(static_cast<int>(particles[i].x), static_cast<int>(particles[i].y),
                         sz, sz, particles[i].color);
            }
        }

        for (int i = 0; i < MAX_BANNERS; ++i) {
            if (banners[i].life > 0) {
                int cx = static_cast<int>(banners[i].x);
                int cy = static_cast<int>(banners[i].y);
                drawTextCentered(cx + 1, cy + 1, banners[i].text, COL_PANEL_DARK, banners[i].scale);
                drawTextCentered(cx, cy, banners[i].text, banners[i].color, banners[i].scale);
            }
        }
    }

    void renderSecondChanceModal() {
        constexpr int MX = 46;
        constexpr int MY = 58;
        constexpr int MW = 228;
        constexpr int MH = 124;

        fillRect(MX, MY, MW, MH, COL_PANEL_DARK);
        drawRect(MX, MY, MW, MH, COL_CYAN);
        drawRect(MX + 1, MY + 1, MW - 2, MH - 2, COL_CYAN);

        drawTextCentered(160, MY + 14, "NO MOVES LEFT!", COL_DANGER, 2);
        drawTextCentered(160, MY + 42, "USE ONE-TIME SECOND CHANCE?", COL_TEXT, 1);
        drawTextCentered(160, MY + 56, "(CLEARS 3x3 BOARD AREA)", COL_GOLD, 1);

        // Revive button
        int b1x = MX + 20, b1y = MY + 80, bw = 86, bh = 28;
        fillRect(b1x, b1y, bw, bh, promptChoice == 0 ? COL_SUCCESS : COL_PANEL);
        drawRect(b1x, b1y, bw, bh, promptChoice == 0 ? COL_TEXT : COL_BORDER);
        drawTextCentered(b1x + bw / 2, b1y + 10, "REVIVE [Y]", promptChoice == 0 ? COL_PANEL_DARK : COL_TEXT, 1);

        // End Run button
        int b2x = MX + 122;
        fillRect(b2x, b1y, bw, bh, promptChoice == 1 ? COL_DANGER : COL_PANEL);
        drawRect(b2x, b1y, bw, bh, promptChoice == 1 ? COL_TEXT : COL_BORDER);
        drawTextCentered(b2x + bw / 2, b1y + 10, "END [N]", promptChoice == 1 ? COL_PANEL_DARK : COL_TEXT, 1);
    }

    void renderGameOverModal() {
        constexpr int MX = 42;
        constexpr int MY = 44;
        constexpr int MW = 236;
        constexpr int MH = 152;

        fillRect(MX, MY, MW, MH, COL_PANEL_DARK);
        drawRect(MX, MY, MW, MH, COL_GOLD);
        drawRect(MX + 1, MY + 1, MW - 2, MH - 2, COL_GOLD);

        drawTextCentered(160, MY + 14, "GAME OVER", COL_DANGER, 2);

        char buf[32];
        std::snprintf(buf, sizeof(buf), "FINAL SCORE: %d", score);
        drawTextCentered(160, MY + 44, buf, COL_TEXT, 1);

        std::snprintf(buf, sizeof(buf), "BEST SCORE:  %d", bestScore);
        drawTextCentered(160, MY + 60, buf, COL_GOLD, 1);

        std::snprintf(buf, sizeof(buf), "LINES: %d   MAX COMBO: x%d", linesCleared, maxCombo);
        drawTextCentered(160, MY + 78, buf, COL_CYAN, 1);

        fillRect(MX + 34, MY + 104, MW - 68, 30, COL_PANEL);
        drawRect(MX + 34, MY + 104, MW - 68, 30, COL_SUCCESS);
        drawTextCentered(160, MY + 115, "[ENTER] PLAY AGAIN", COL_SUCCESS, 1);
    }
};

// ============================================================================
// Entry Point
// ============================================================================
int main(int argc, char* argv[]) {
    if (!has_colors) return 0;

    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    lcd_init(SCR_320x240_565);

    const char* exePath = (argc > 0 && argv[0]) ? argv[0] : "/documents/BlockBlast.tns";
    BlockBlastGame game(exePath);
    game.run();

    lcd_init(SCR_TYPE_INVALID);
    return 0;
}