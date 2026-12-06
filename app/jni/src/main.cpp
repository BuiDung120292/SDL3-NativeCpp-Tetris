#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cctype>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

constexpr int COLS = 10;
constexpr int ROWS = 20;

const SDL_Color PIECE_COLORS[8] = {
        {30, 41, 59, 255},    // 0: Nền ô trống
        {56, 189, 248, 255},  // 1: I - Xanh lơ
        {59, 130, 246, 255},  // 2: J - Xanh dương
        {249, 115, 22, 255},  // 3: L - Cam
        {234, 179, 8, 255},   // 4: O - Vàng
        {34, 197, 94, 255},   // 5: S - Xanh lá
        {168, 85, 247, 255},  // 6: T - Tím
        {239, 68, 68, 255}    // 7: Z - Đỏ
};

// Ma trận 4 trạng thái xoay chuẩn quanh tâm (Không bị giật lên xuống khi xoay)
const int SHAPES[7][4][4][4] = {
        // 0: Khối I (Nằm hàng 1 <-> Đứng cột 1/2)
        {
                {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}},
                {{0,0,1,0}, {0,0,1,0}, {0,0,1,0}, {0,0,1,0}},
                {{0,0,0,0}, {0,0,0,0}, {1,1,1,1}, {0,0,0,0}},
                {{0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0}}
        },
        // 1: Khối J
        {
                {{1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,1,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}},
                {{0,0,0,0}, {1,1,1,0}, {0,0,1,0}, {0,0,0,0}},
                {{0,1,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,0,0}}
        },
        // 2: Khối L
        {
                {{0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,0,0}, {0,1,0,0}, {0,1,1,0}, {0,0,0,0}},
                {{0,0,0,0}, {1,1,1,0}, {1,0,0,0}, {0,0,0,0}},
                {{1,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}}
        },
        // 3: Khối O
        {
                {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}
        },
        // 4: Khối S
        {
                {{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}},
                {{0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0}},
                {{1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0}}
        },
        // 5: Khối T
        {
                {{0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,1,0,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}},
                {{0,0,0,0}, {1,1,1,0}, {0,1,0,0}, {0,0,0,0}},
                {{0,1,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0}}
        },
        // 6: Khối Z
        {
                {{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},
                {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}},
                {{0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0}},
                {{0,1,0,0}, {1,1,0,0}, {1,0,0,0}, {0,0,0,0}}
        }
};

struct Glyph { char c; uint8_t rows[7]; };
const Glyph FALLBACK_FONT[] = {
        {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
        {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
        {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
        {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
        {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
        {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
        {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
        {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}},
        {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
        {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
        {'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
        {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
        {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
        {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
        {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
        {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
        {'W', {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}},
        {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
        {'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}},
        {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
        {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
        {'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}},
        {'3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}},
        {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}},
        {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
        {'6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}},
        {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
        {'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}},
        {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
        {':', {0x00,0x04,0x04,0x00,0x04,0x04,0x00}},
        {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}},
        {' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00}}
};

struct PoppinsFont {
    SDL_Texture* atlasTex;
    stbtt_bakedchar cdata[96];
    float basePixelHeight;
    bool loaded;
};

struct Button {
    SDL_FRect rect;
    const char* label;
    int action;
    bool pressed;
    SDL_FingerID fingerId;
};

struct AppState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_AudioStream* audioStream;
    PoppinsFont font;

    int winW;
    int winH;

    int board[ROWS][COLS];
    int curType;
    int curRot;
    int curX;
    int curY;
    int nextType;

    int score;
    int highScore;
    int lines;
    int level;
    bool gameOver;

    Uint64 lastDropTime;
    Uint64 lastHardDropClickTime; // Chống bấm đúp nút DROP quá nhanh
    Button buttons[6];
    char savePath[512];
};

static inline float MinF(float a, float b) { return a < b ? a : b; }
static inline float MaxF(float a, float b) { return a > b ? a : b; }
static inline int MaxI(int a, int b) { return a > b ? a : b; }

bool TryLoadFontFile(AppState* state, const char* assetPath, float bakeSize) {
    size_t dataSize = 0;
    void* ttfBuffer = SDL_LoadFile(assetPath, &dataSize);
    if (!ttfBuffer) return false;

    const int atlasW = 1024;
    const int atlasH = 1024;
    unsigned char* tempBitmap = (unsigned char*)SDL_malloc(atlasW * atlasH);
    if (!tempBitmap) {
        SDL_free(ttfBuffer);
        return false;
    }

    int res = stbtt_BakeFontBitmap((const unsigned char*)ttfBuffer, 0, bakeSize,
                                   tempBitmap, atlasW, atlasH, 32, 96, state->font.cdata);
    SDL_free(ttfBuffer);

    if (res <= 0) {
        SDL_free(tempBitmap);
        return false;
    }

    uint32_t* pixels = (uint32_t*)SDL_malloc(atlasW * atlasH * sizeof(uint32_t));
    for (int i = 0; i < atlasW * atlasH; ++i) {
        uint8_t alpha = tempBitmap[i];
        pixels[i] = ((uint32_t)alpha << 24) | 0x00FFFFFF;
    }
    SDL_free(tempBitmap);

    SDL_Surface* surf = SDL_CreateSurfaceFrom(atlasW, atlasH, SDL_PIXELFORMAT_ABGR8888, pixels, atlasW * 4);
    state->font.atlasTex = SDL_CreateTextureFromSurface(state->renderer, surf);
    SDL_DestroySurface(surf);
    SDL_free(pixels);

    if (!state->font.atlasTex) return false;

    SDL_SetTextureScaleMode(state->font.atlasTex, SDL_SCALEMODE_LINEAR);
    SDL_SetTextureBlendMode(state->font.atlasTex, SDL_BLENDMODE_BLEND);
    state->font.basePixelHeight = bakeSize;
    state->font.loaded = true;
    return true;
}

void InitPoppinsFont(AppState* state, float bakeSize) {
    const char* candidates[] = {
            "Poppins-Bold.ttf",
            "poppins-bold.ttf",
            "Poppins-SemiBold.ttf",
            "Poppins-Regular.ttf",
            "poppins.ttf",
            "fonts/Poppins-Bold.ttf",
            "font.ttf"
    };
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        if (TryLoadFontFile(state, candidates[i], bakeSize)) return;
    }
}

void DrawFallbackText(SDL_Renderer* renderer, const char* text, float x, float y, float targetPixelH, SDL_Color color, bool center) {
    size_t len = std::strlen(text);
    float scale = MaxF(2.0f, targetPixelH / 7.0f);
    float charW = 6.0f * scale;
    float totalW = len * charW - scale;
    float startX = center ? (x - totalW * 0.5f) : x;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    for (size_t i = 0; i < len; ++i) {
        char ch = (char)std::toupper((unsigned char)text[i]);
        const uint8_t* rows = nullptr;
        for (size_t g = 0; g < sizeof(FALLBACK_FONT) / sizeof(FALLBACK_FONT[0]); ++g) {
            if (FALLBACK_FONT[g].c == ch) { rows = FALLBACK_FONT[g].rows; break; }
        }
        if (!rows) continue;
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (rows[r] & (1 << (4 - c))) {
                    SDL_FRect px = { startX + i * charW + c * scale, y + r * scale, scale, scale };
                    SDL_RenderFillRect(renderer, &px);
                }
            }
        }
    }
}

float MeasurePoppinsWidth(const PoppinsFont* font, const char* text, float scale) {
    float x = 0.0f, y = 0.0f;
    for (const char* p = text; *p; ++p) {
        unsigned char c = (unsigned char)(*p);
        if (c >= 32 && c < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(font->cdata, 1024, 1024, c - 32, &x, &y, &q, 1);
        }
    }
    return x * scale;
}

void DrawText(AppState* state, const char* text, float x, float y, float targetPixelH, SDL_Color color, bool center = false) {
    if (!text || text[0] == '\0') return;

    if (!state->font.loaded) {
        DrawFallbackText(state->renderer, text, x, y, targetPixelH, color, center);
        return;
    }

    float scale = targetPixelH / state->font.basePixelHeight;
    float startX = x;
    if (center) {
        float w = MeasurePoppinsWidth(&state->font, text, scale);
        startX = x - w * 0.5f;
    }

    float curX = 0.0f;
    float curY = state->font.basePixelHeight * 0.8f;

    SDL_SetTextureColorMod(state->font.atlasTex, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(state->font.atlasTex, color.a);

    for (const char* p = text; *p; ++p) {
        unsigned char c = (unsigned char)(*p);
        if (c >= 32 && c < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(state->font.cdata, 1024, 1024, c - 32, &curX, &curY, &q, 1);

            SDL_FRect src = {
                    q.s0 * 1024.0f,
                    q.t0 * 1024.0f,
                    (q.s1 - q.s0) * 1024.0f,
                    (q.t1 - q.t0) * 1024.0f
            };
            SDL_FRect dst = {
                    startX + q.x0 * scale,
                    y + q.y0 * scale,
                    (q.x1 - q.x0) * scale,
                    (q.y1 - q.y0) * scale
            };
            SDL_RenderTexture(state->renderer, state->font.atlasTex, &src, &dst);
        }
    }
}
void PlayBeep(AppState* state, float freq, int durationMs) {
    if (!state->audioStream) return;
    const int sampleRate = 44100;
    int numSamples = (sampleRate * durationMs) / 1000;
    int16_t* samples = (int16_t*)SDL_malloc(numSamples * sizeof(int16_t));
    if (!samples) return;
    for (int i = 0; i < numSamples; ++i) {
        float t = (float)i / sampleRate;
        float envelope = 1.0f - ((float)i / numSamples);
        float wave = (std::sin(2.0f * 3.14159f * freq * t) > 0) ? 1.0f : -1.0f;
        samples[i] = (int16_t)(wave * 3000.0f * envelope);
    }
    SDL_PutAudioStreamData(state->audioStream, samples, numSamples * sizeof(int16_t));
    SDL_free(samples);
}
void LoadHighScore(AppState* state) {
    state->savePath[0] = '\0';
    char* pref = SDL_GetPrefPath("MyStudio", "TetrisSDL3");
    if (pref) {
        SDL_snprintf(state->savePath, sizeof(state->savePath), "%shighscore.dat", pref);
        SDL_free(pref);
        FILE* f = std::fopen(state->savePath, "rb");
        if (f) {
            std::fread(&state->highScore, sizeof(int), 1, f);
            std::fclose(f);
        }
    }
}
void SaveHighScore(AppState* state) {
    if (state->savePath[0] == '\0') return;
    FILE* f = std::fopen(state->savePath, "wb");
    if (f) {
        std::fwrite(&state->highScore, sizeof(int), 1, f);
        std::fclose(f);
    }
}
bool CheckCollision(AppState* state, int type, int rot, int nx, int ny) {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (SHAPES[type][rot][r][c]) {
                int bx = nx + c;
                int by = ny + r;
                if (bx < 0 || bx >= COLS || by >= ROWS) return true;
                if (by >= 0 && state->board[by][bx] != 0) return true;
            }
        }
    }
    return false;
}
void SpawnPiece(AppState* state) {
    state->curType = state->nextType;
    state->nextType = std::rand() % 7;
    state->curRot = 0;
    state->curX = 3;
    state->curY = 0;
    if (CheckCollision(state, state->curType, state->curRot, state->curX, state->curY)) {
        state->gameOver = true;
        PlayBeep(state, 150.0f, 400);
        if (state->score > state->highScore) {
            state->highScore = state->score;
            SaveHighScore(state);
        }
    }
}
void ResetGame(AppState* state) {
    std::memset(state->board, 0, sizeof(state->board));
    state->score = 0;
    state->lines = 0;
    state->level = 1;
    state->gameOver = false;
    state->nextType = std::rand() % 7;
    SpawnPiece(state);
    state->lastDropTime = SDL_GetTicks();
    PlayBeep(state, 520.0f, 120);
}
void LockPiece(AppState* state) {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (SHAPES[state->curType][state->curRot][r][c]) {
                int bx = state->curX + c;
                int by = state->curY + r;
                if (by >= 0 && by < ROWS && bx >= 0 && bx < COLS) {
                    state->board[by][bx] = state->curType + 1;
                }
            }
        }
    }
    int cleared = 0;
    for (int r = ROWS - 1; r >= 0; --r) {
        bool full = true;
        for (int c = 0; c < COLS; ++c) {
            if (state->board[r][c] == 0) { full = false; break; }
        }
        if (full) {
            cleared++;
            for (int rr = r; rr > 0; --rr) {
                for (int c = 0; c < COLS; ++c) {
                    state->board[rr][c] = state->board[rr - 1][c];
                }
            }
            for (int c = 0; c < COLS; ++c) state->board[0][c] = 0;
            r++;
        }
    }
    if (cleared > 0) {
        const int pts[5] = {0, 100, 300, 500, 800};
        state->score += pts[cleared] * state->level;
        state->lines += cleared;
        state->level = 1 + (state->lines / 10);
        if (state->score > state->highScore) {
            state->highScore = state->score;
            SaveHighScore(state);
        }
        PlayBeep(state, 880.0f, 150);
    } else {
        PlayBeep(state, 220.0f, 50);
    }
    SpawnPiece(state);
}
void HandleAction(AppState* state, int action) {
    if (action == 5) { // RESTART
        ResetGame(state);
        return;
    }
    if (state->gameOver) return;
    if (action == 0) { // LEFT
        if (!CheckCollision(state, state->curType, state->curRot, state->curX - 1, state->curY)) {
            state->curX--;
            PlayBeep(state, 350.0f, 30);
        }
    } else if (action == 1) { // RIGHT
        if (!CheckCollision(state, state->curType, state->curRot, state->curX + 1, state->curY)) {
            state->curX++;
            PlayBeep(state, 350.0f, 30);
        }
    } else if (action == 2) { // ROTATE (Fix xoay đứng <-> nằm mượt mà, hỗ trợ Wall-Kick 2 chiều)
        int nextRot = (state->curRot + 1) % 4;
// Thử lần lượt: tại chỗ -> đẩy trái 1,2 ô -> đẩy phải 1,2 ô -> đẩy xuống 1 ô (nếu sát trần) -> đẩy lên 1 ô (nếu sát đáy)
        const int kickX[] = { 0, -1,  1, -2,  2,  0,  0, -1,  1 };
        const int kickY[] = { 0,  0,  0,  0,  0,  1, -1, -1, -1 };
        for (int i = 0; i < 9; ++i) {
            int tx = state->curX + kickX[i];
            int ty = state->curY + kickY[i];
            if (!CheckCollision(state, state->curType, nextRot, tx, ty)) {
                state->curX = tx;
                state->curY = ty;
                state->curRot = nextRot;
                PlayBeep(state, 480.0f, 40);
                break;
            }
        }
    } else if (action == 3) { // DOWN
        if (!CheckCollision(state, state->curType, state->curRot, state->curX, state->curY + 1)) {
            state->curY++;
            state->score += 1;
        } else {
            LockPiece(state);
        }
        state->lastDropTime = SDL_GetTicks();
    } else if (action == 4) { // HARD DROP (Có chống bấm đúp 180ms để không bao giờ rớt 2-3 khối)
        Uint64 now = SDL_GetTicks();
        if (now - state->lastHardDropClickTime < 180) {
            return;
        }
        state->lastHardDropClickTime = now;
        int dropped = 0;
        while (!CheckCollision(state, state->curType, state->curRot, state->curX, state->curY + 1)) {
            state->curY++;
            dropped++;
        }
        state->score += dropped * 2;
        LockPiece(state);
        state->lastDropTime = now;
    }
}
void UpdateLayout(AppState* state) {
    SDL_GetWindowSizeInPixels(state->window, &state->winW, &state->winH);
    float w = (float)state->winW;
    float h = (float)state->winH;
    float btnAreaH = h * 0.11f;
    float btnGap = w * 0.015f;
    float btnW = (w - btnGap * 7.0f) / 6.0f;
    float btnY = h - btnAreaH - (h * 0.025f);
    const char* labels[6] = {"LEFT", "RIGHT", "ROTATE", "DOWN", "DROP", "RESTART"};
    for (int i = 0; i < 6; ++i) {
        state->buttons[i].rect = { btnGap + i * (btnW + btnGap), btnY, btnW, btnAreaH };
        state->buttons[i].label = labels[i];
        state->buttons[i].action = i;
        state->buttons[i].pressed = false;
        state->buttons[i].fingerId = 0;
    }
}
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    std::srand((unsigned int)std::time(nullptr));
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
// Tắt việc SDL tự sinh sự kiện chuột giả lập từ thao tác chạm cảm ứng
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    AppState* state = (AppState*)SDL_calloc(1, sizeof(AppState));
    *appstate = state;
    state->winW = 1080;
    state->winH = 2400;
    SDL_CreateWindowAndRenderer("Tetris SDL3", 1080, 2400, SDL_WINDOW_FULLSCREEN, &state->window, &state->renderer);
    SDL_SetRenderDrawBlendMode(state->renderer, SDL_BLENDMODE_BLEND);
    InitPoppinsFont(state, 72.0f);
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, 44100 };
    state->audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (state->audioStream) SDL_ResumeAudioDevice(SDL_GetAudioStreamDevice(state->audioStream));
    LoadHighScore(state);
    UpdateLayout(state);
    ResetGame(state);
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
    AppState* state = (AppState*)appstate;
    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event->type == SDL_EVENT_WINDOW_RESIZED) {
        UpdateLayout(state);
    }
// 1. Xử lý cảm ứng trên điện thoại thật (Chỉ nhận đúng ngón tay chạm xuống)
    if (event->type == SDL_EVENT_FINGER_DOWN) {
        float px = event->tfinger.x * state->winW;
        float py = event->tfinger.y * state->winH;
        for (int i = 0; i < 6; ++i) {
            Button& b = state->buttons[i];
            if (px >= b.rect.x && px <= b.rect.x + b.rect.w &&
                py >= b.rect.y && py <= b.rect.y + b.rect.h) {
                b.pressed = true;
                b.fingerId = event->tfinger.fingerID;
                HandleAction(state, b.action);
                break;
            }
        }
    }
    if (event->type == SDL_EVENT_FINGER_UP) {
        for (int i = 0; i < 6; ++i) {
            if (state->buttons[i].fingerId == event->tfinger.fingerID) {
                state->buttons[i].pressed = false;
                state->buttons[i].fingerId = 0;
            }
        }
    }
// 2. Xử lý chuột thật khi test trên máy tính (Bỏ qua chuột giả lập từ cảm ứng)
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.which != SDL_TOUCH_MOUSEID) {
        float px = event->button.x;
        float py = event->button.y;
        for (int i = 0; i < 6; ++i) {
            Button& b = state->buttons[i];
            if (px >= b.rect.x && px <= b.rect.x + b.rect.w &&
                py >= b.rect.y && py <= b.rect.y + b.rect.h) {
                b.pressed = true;
                HandleAction(state, b.action);
                break;
            }
        }
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_UP && event->button.which != SDL_TOUCH_MOUSEID) {
        for (int i = 0; i < 6; ++i) state->buttons[i].pressed = false;
    }
// 3. Bàn phím vật lý
    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        switch (event->key.key) {
            case SDLK_LEFT:  HandleAction(state, 0); break;
            case SDLK_RIGHT: HandleAction(state, 1); break;
            case SDLK_UP:    HandleAction(state, 2); break;
            case SDLK_DOWN:  HandleAction(state, 3); break;
            case SDLK_SPACE: HandleAction(state, 4); break;
            case SDLK_R:     HandleAction(state, 5); break;
        }
    }
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppIterate(void* appstate) {
    AppState* state = (AppState*)appstate;
    if (!state->gameOver) {
        Uint64 now = SDL_GetTicks();
        Uint64 interval = (Uint64)MaxI(100, 800 - (state->level - 1) * 70);
        if (now - state->lastDropTime >= interval) {
            if (!CheckCollision(state, state->curType, state->curRot, state->curX, state->curY + 1)) {
                state->curY++;
            } else {
                LockPiece(state);
            }
            state->lastDropTime = now;
        }
    }
    SDL_SetRenderDrawColor(state->renderer, 15, 23, 42, 255);
    SDL_RenderClear(state->renderer);
    float w = (float)state->winW;
    float h = (float)state->winH;
    float marginX = w * 0.03f;
    float topY = h * 0.045f;
    float headerH = h * 0.13f;
    float labelSize = MaxF(24.0f, w * 0.028f);
    float valSize = MaxF(34.0f, w * 0.042f);
    SDL_Color white = {248, 250, 252, 255};
    SDL_Color muted = {148, 163, 184, 255};
    SDL_Color accent = {56, 189, 248, 255};
    char buf[32];
    DrawText(state, "SCORE", marginX, topY, labelSize, muted);
    SDL_snprintf(buf, sizeof(buf), "%d", state->score);
    DrawText(state, buf, marginX, topY + labelSize * 1.15f, valSize, white);
    DrawText(state, "HIGH", marginX, topY + headerH * 0.54f, labelSize, muted);
    SDL_snprintf(buf, sizeof(buf), "%d", state->highScore);
    DrawText(state, buf, marginX, topY + headerH * 0.54f + labelSize * 1.15f, valSize * 0.9f, accent);
    float col2X = w * 0.38f;
    DrawText(state, "LINES", col2X, topY, labelSize, muted);
    SDL_snprintf(buf, sizeof(buf), "%d", state->lines);
    DrawText(state, buf, col2X, topY + labelSize * 1.15f, valSize, white);
    DrawText(state, "LEVEL", col2X, topY + headerH * 0.54f, labelSize, muted);
    SDL_snprintf(buf, sizeof(buf), "%d", state->level);
    DrawText(state, buf, col2X, topY + headerH * 0.54f + labelSize * 1.15f, valSize * 0.9f, white);
    float nextBoxW = w * 0.26f;
    float nextBoxH = headerH;
    float nextBoxX = w - marginX - nextBoxW;
    SDL_FRect nextRect = { nextBoxX, topY, nextBoxW, nextBoxH };
    SDL_SetRenderDrawColor(state->renderer, 30, 41, 59, 255);
    SDL_RenderFillRect(state->renderer, &nextRect);
    SDL_SetRenderDrawColor(state->renderer, 71, 85, 105, 255);
    SDL_RenderRect(state->renderer, &nextRect);
    DrawText(state, "NEXT", nextBoxX + nextBoxW * 0.5f, topY + labelSize * 0.35f, labelSize * 0.9f, muted, true);
    float miniCell = MinF(nextBoxW / 5.5f, (nextBoxH - labelSize * 1.5f) / 4.2f);
    float previewStartX = nextBoxX + (nextBoxW - miniCell * 4.0f) * 0.5f;
    float previewStartY = topY + labelSize * 1.5f;
    SDL_Color nextCol = PIECE_COLORS[state->nextType + 1];
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (SHAPES[state->nextType][0][r][c]) {
                SDL_FRect cell = {
                        previewStartX + c * miniCell + 2.0f,
                        previewStartY + r * miniCell + 2.0f,
                        miniCell - 4.0f,
                        miniCell - 4.0f
                };
                SDL_SetRenderDrawColor(state->renderer, nextCol.r, nextCol.g, nextCol.b, 255);
                SDL_RenderFillRect(state->renderer, &cell);
            }
        }
    }
    float boardTop = topY + headerH + h * 0.02f;
    float boardBottom = state->buttons[0].rect.y - h * 0.02f;
    float availW = w - marginX * 2.0f;
    float availH = boardBottom - boardTop;
    float cellSize = MinF(availW / COLS, availH / ROWS);
    float boardW = cellSize * COLS;
    float boardH = cellSize * ROWS;
    float boardX = (w - boardW) * 0.5f;
    float boardY = boardTop + (availH - boardH) * 0.5f;
    SDL_FRect boardBg = { boardX, boardY, boardW, boardH };
    SDL_SetRenderDrawColor(state->renderer, 30, 41, 59, 255);
    SDL_RenderFillRect(state->renderer, &boardBg);
    SDL_SetRenderDrawColor(state->renderer, 51, 65, 85, 110);
    for (int c = 1; c < COLS; ++c) {
        SDL_RenderLine(state->renderer, boardX + c * cellSize, boardY, boardX + c * cellSize, boardY + boardH);
    }
    for (int r = 1; r < ROWS; ++r) {
        SDL_RenderLine(state->renderer, boardX, boardY + r * cellSize, boardX + boardW, boardY + r * cellSize);
    }
    float pad = MaxF(2.0f, cellSize * 0.04f);
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            int val = state->board[r][c];
            if (val != 0) {
                SDL_Color col = PIECE_COLORS[val];
                SDL_FRect rect = {
                        boardX + c * cellSize + pad,
                        boardY + r * cellSize + pad,
                        cellSize - pad * 2.0f,
                        cellSize - pad * 2.0f
                };
                SDL_SetRenderDrawColor(state->renderer, col.r, col.g, col.b, 255);
                SDL_RenderFillRect(state->renderer, &rect);
            }
        }
    }
    if (!state->gameOver) {
        int ghostY = state->curY;
        while (!CheckCollision(state, state->curType, state->curRot, state->curX, ghostY + 1)) {
            ghostY++;
        }
        SDL_Color curCol = PIECE_COLORS[state->curType + 1];
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (SHAPES[state->curType][state->curRot][r][c]) {
                    int gx = state->curX + c;
                    int gy = ghostY + r;
                    if (gy >= 0 && gy < ROWS) {
                        SDL_FRect gRect = {
                                boardX + gx * cellSize + pad,
                                boardY + gy * cellSize + pad,
                                cellSize - pad * 2.0f,
                                cellSize - pad * 2.0f
                        };
                        SDL_SetRenderDrawColor(state->renderer, curCol.r, curCol.g, curCol.b, 65);
                        SDL_RenderFillRect(state->renderer, &gRect);
                        SDL_SetRenderDrawColor(state->renderer, curCol.r, curCol.g, curCol.b, 190);
                        SDL_RenderRect(state->renderer, &gRect);
                    }
                }
            }
        }
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (SHAPES[state->curType][state->curRot][r][c]) {
                    int bx = state->curX + c;
                    int by = state->curY + r;
                    if (by >= 0 && by < ROWS) {
                        SDL_FRect pRect = {
                                boardX + bx * cellSize + pad,
                                boardY + by * cellSize + pad,
                                cellSize - pad * 2.0f,
                                cellSize - pad * 2.0f
                        };
                        SDL_SetRenderDrawColor(state->renderer, curCol.r, curCol.g, curCol.b, 255);
                        SDL_RenderFillRect(state->renderer, &pRect);
                    }
                }
            }
        }
    }
    SDL_SetRenderDrawColor(state->renderer, 100, 116, 139, 255);
    SDL_RenderRect(state->renderer, &boardBg);
    if (state->gameOver) {
        SDL_FRect overlay = { boardX, boardY + boardH * 0.35f, boardW, boardH * 0.25f };
        SDL_SetRenderDrawColor(state->renderer, 15, 23, 42, 235);
        SDL_RenderFillRect(state->renderer, &overlay);
        SDL_SetRenderDrawColor(state->renderer, 239, 68, 68, 255);
        SDL_RenderRect(state->renderer, &overlay);
        float goSize = MaxF(42.0f, boardW * 0.11f);
        SDL_Color red = {239, 68, 68, 255};
        DrawText(state, "GAME OVER", boardX + boardW * 0.5f, overlay.y + overlay.h * 0.20f, goSize, red, true);
        DrawText(state, "TAP RESTART", boardX + boardW * 0.5f, overlay.y + overlay.h * 0.60f, goSize * 0.52f, white, true);
    }
    for (int i = 0; i < 6; ++i) {
        const Button& b = state->buttons[i];
        if (b.action == 5) {
            SDL_SetRenderDrawColor(state->renderer, b.pressed ? 71 : 51, b.pressed ? 85 : 65, b.pressed ? 105 : 85, 255);
        } else {
            SDL_SetRenderDrawColor(state->renderer, b.pressed ? 56 : 30, b.pressed ? 189 : 41, b.pressed ? 248 : 59, 255);
        }
        SDL_RenderFillRect(state->renderer, &b.rect);
        SDL_SetRenderDrawColor(state->renderer, 100, 116, 139, 255);
        SDL_RenderRect(state->renderer, &b.rect);
        float btnFontSize = MinF(b.rect.h * 0.28f, b.rect.w * 0.22f);
        if (std::strlen(b.label) >= 6) btnFontSize *= 0.85f;
        float textY = b.rect.y + (b.rect.h - btnFontSize) * 0.5f;
        DrawText(state, b.label, b.rect.x + b.rect.w * 0.5f, textY, btnFontSize, white, true);
    }
    SDL_RenderPresent(state->renderer);
    return SDL_APP_CONTINUE;
}
void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    AppState* state = (AppState*)appstate;
    if (state) {
        if (state->font.atlasTex) SDL_DestroyTexture(state->font.atlasTex);
        if (state->audioStream) SDL_DestroyAudioStream(state->audioStream);
        if (state->renderer) SDL_DestroyRenderer(state->renderer);
        if (state->window) SDL_DestroyWindow(state->window);
        SDL_free(state);
    }
}