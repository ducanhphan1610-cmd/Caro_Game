#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ui.h"
#include "board.h"

/* ============================================================
 *  BANG MAU: giay kem am & go sang
 * ============================================================ */
static const Color PALETTE_BG = { 251, 247, 240, 255 };
static const Color PALETTE_BG_BOTTOM = { 244, 236, 222, 255 };
static const Color PALETTE_CARD = { 255, 253, 248, 255 };
static const Color PALETTE_BOARD_BG = { 255, 254, 250, 255 };
static const Color PALETTE_GRID = { 226, 213, 194, 255 };
static const Color PALETTE_WOOD_FRAME = { 214, 192, 162, 255 };
static const Color PALETTE_WOOD_BODY = { 228, 205, 170, 255 };
static const Color PALETTE_WOOD_DARK = { 154, 123,  86, 255 };
static const Color PALETTE_TEXT_MAIN = { 54,  43,  36, 255 };
static const Color PALETTE_TEXT_SUB = { 122, 105,  88, 255 };
static const Color PALETTE_BTN_IDLE = { 238, 226, 207, 255 };
static const Color PALETTE_BTN_HOVER = { 226, 208, 182, 255 };
static const Color PALETTE_BTN_ACTIVE = { 214, 188, 152, 255 };
static const Color PALETTE_HOVER_CELL = { 253, 230, 138, 185 };
static const Color PALETTE_WIN_BG = { 187, 247, 208, 225 };
static const Color PALETTE_WIN_LINE = { 22, 163,  74, 255 };
static const Color PALETTE_SHADOW_BASE = { 120,  98,  70, 255 };
static const Color PALETTE_OUTLINE = { 255, 247, 234, 255 };

static const Color PLAYER_COLORS[4] = {
    { 194,  65,  12, 255 },   /* 0: Terracotta */
    { 15, 118, 110, 255 },   /* 1: Teal */
    { 21, 128,  61, 255 },   /* 2: Forest Green */
    { 180,  83,   9, 255 }    /* 3: Amber */
};

/* ============================================================
 *  FONT (tu dong tim font dep, neu khong co thi dung font mac dinh)
 * ============================================================ */
static Font g_fontReg;
static Font g_fontBold;
static bool g_fontRegOwned = false;
static bool g_fontBoldOwned = false;

#define F_REG  g_fontReg
#define F_BOLD g_fontBold

static bool LoadUIFont(Font* out, const char* const paths[]) {
    for (int i = 0; paths[i] != NULL; i++) {
        if (FileExists(paths[i])) {
            Font f = LoadFontEx(paths[i], 56, NULL, 0);
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                *out = f;
                return true;
            }
        }
    }
    return false;
}

static float Spc(Font f, float size) {
    return (f.texture.id == GetFontDefault().texture.id) ? size / 10.0f : 0.0f;
}

static float TW(Font f, const char* t, float size) {
    return MeasureTextEx(f, t, size, Spc(f, size)).x;
}

static void TD(Font f, const char* t, float x, float y, float size, Color c) {
    DrawTextEx(f, t, (Vector2) { roundf(x), roundf(y) }, size, Spc(f, size), c);
}

/* ============================================================
 *  TIEN ICH
 * ============================================================ */
static Color Mix(Color a, Color b, float t) {
    return (Color) {
        (unsigned char)(a.r + (b.r - a.r) * t),
            (unsigned char)(a.g + (b.g - a.g) * t),
            (unsigned char)(a.b + (b.b - a.b) * t),
            255
    };
}

static float EaseOutBack(float t) {
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static float Pulse(float speed) {
    return 0.5f + 0.5f * sinf((float)GetTime() * speed);
}

Rectangle UIMenuItemRect(int i) {
    return (Rectangle) { SCREEN_W / 2.0f - 190.0f + 36.0f, 118.0f + 22.0f + i * 57.0f, 308.0f, 44.0f };
}

void InitRaylibUI(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Caro Game - Light Mode (raylib)");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    g_fontReg = GetFontDefault();
    g_fontBold = GetFontDefault();

    /* Dat file font vao thu muc assets/ (vi du Roboto) hoac dung font Windows */
    static const char* const regPaths[] = {
        "assets/Roboto-Medium.ttf", "assets/Roboto-Regular.ttf",
        "assets/fonts/Roboto-Medium.ttf", "assets/fonts/Roboto-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf", NULL
    };
    static const char* const boldPaths[] = {
        "assets/Roboto-Bold.ttf", "assets/fonts/Roboto-Bold.ttf",
        "C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf", NULL
    };

    Font f;
    if (LoadUIFont(&f, regPaths)) { g_fontReg = f; g_fontRegOwned = true; }
    if (LoadUIFont(&f, boldPaths)) { g_fontBold = f; g_fontBoldOwned = true; }
    else if (g_fontRegOwned) { g_fontBold = g_fontReg; }
}

void CloseRaylibUI(void) {
    if (g_fontBoldOwned) UnloadFont(g_fontBold);
    if (g_fontRegOwned)  UnloadFont(g_fontReg);
    CloseWindow();
}

void PlayBeep(int freq, int ms) {
    if (!g_game.settings.SoundEnabled) return;
    (void)freq;
    (void)ms;
}

/* ============================================================
 *  THANH PHAN GIAO DIEN CO BAN
 * ============================================================ */
static void DrawSoftShadow(Rectangle r, float roundness) {
    for (int i = 3; i >= 1; i--) {
        float e = i * 2.0f;
        Rectangle s = { r.x - e + 1.0f, r.y - e + 4.0f, r.width + 2.0f * e, r.height + 2.0f * e };
        DrawRectangleRounded(s, roundness, 12, Fade(PALETTE_SHADOW_BASE, 0.055f));
    }
}

static void DrawCardBox(Rectangle r, float roundness, Color fill, Color border) {
    DrawSoftShadow(r, roundness);
    DrawRectangleRounded(r, roundness, 12, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 12, 2.0f, border);
    DrawLine((int)(r.x + 16.0f), (int)r.y + 3, (int)(r.x + r.width - 16.0f), (int)r.y + 3, Fade(WHITE, 0.75f));
}

/* Ve than nut go (nen + bong + vien). Tra ve hinh chu nhat thuc te (da nhac len khi hover) */
static Rectangle DrawButtonBody(Rectangle r, bool selected, bool hovered, Color accent) {
    float lift = (hovered && !selected) ? 1.5f : 0.0f;
    Rectangle b = { r.x, r.y - lift, r.width, r.height };

    Color fill = selected ? PALETTE_BTN_ACTIVE : (hovered ? PALETTE_BTN_HOVER : PALETTE_BTN_IDLE);
    Color border = selected ? accent : (hovered ? PALETTE_WOOD_DARK : PALETTE_WOOD_FRAME);

    DrawRectangleRounded((Rectangle) { b.x, b.y + 3.0f, b.width, b.height }, 0.25f, 10, Fade(PALETTE_SHADOW_BASE, 0.20f));
    DrawRectangleRounded(b, 0.25f, 10, fill);
    DrawRectangleRounded((Rectangle) { b.x + 3.0f, b.y + 2.5f, b.width - 6.0f, b.height * 0.42f }, 0.5f, 8, Fade(WHITE, 0.30f));
    DrawRectangleRoundedLinesEx(b, 0.25f, 10, selected ? 2.4f : 1.6f, border);

    if (selected) {
        float pl = Pulse(4.0f);
        DrawRectangleRoundedLinesEx((Rectangle) { b.x - 3.0f, b.y - 3.0f, b.width + 6.0f, b.height + 6.0f }, 0.28f, 10, 3.0f, Fade(accent, 0.10f + 0.12f * pl));
        DrawRectangleRounded((Rectangle) { b.x + 8.0f, b.y + 9.0f, 5.0f, b.height - 18.0f }, 0.5f, 6, Fade(accent, 0.75f + 0.25f * pl));
    }
    return b;
}

static void DrawWoodButton(Rectangle r, const char* text, bool selected, bool hovered, Color accent) {
    Rectangle b = DrawButtonBody(r, selected, hovered, accent);
    float fontSize = (r.height >= 42.0f) ? 20.0f : 16.0f;
    float tw = TW(F_BOLD, text, fontSize);
    TD(F_BOLD, text, b.x + (b.width - tw) / 2.0f, b.y + (b.height - fontSize) / 2.0f - 1.0f, fontSize, PALETTE_TEXT_MAIN);
}

static void DrawRivet(float x, float y) {
    DrawCircleV((Vector2) { x, y + 1.0f }, 4.6f, Fade(PALETTE_SHADOW_BASE, 0.35f));
    DrawCircleV((Vector2) { x, y }, 4.4f, (Color) { 150, 116, 78, 255 });
    DrawCircleV((Vector2) { x - 1.0f, y - 1.0f }, 2.4f, (Color) { 226, 200, 156, 255 });
}

/* Bang hieu go co dinh dinh tan (nhu o anh mau) */
static void DrawPlaque(Rectangle r, const char* text, float fs) {
    DrawSoftShadow(r, 0.38f);
    DrawRectangleRounded(r, 0.38f, 14, (Color) { 198, 162, 120, 255 });
    DrawRectangleRoundedLinesEx(r, 0.38f, 14, 2.0f, PALETTE_WOOD_DARK);

    Rectangle in = { r.x + 5.0f, r.y + 5.0f, r.width - 10.0f, r.height - 10.0f };
    DrawRectangleRounded(in, 0.38f, 14, (Color) { 245, 229, 202, 255 });
    DrawRectangleRoundedLinesEx(in, 0.38f, 14, 1.5f, (Color) { 178, 142, 100, 255 });

    float cy = r.y + r.height / 2.0f;
    DrawRivet(r.x + 15.0f, cy);
    DrawRivet(r.x + r.width - 15.0f, cy);

    float tw = TW(F_BOLD, text, fs);
    float tx = r.x + (r.width - tw) / 2.0f;
    float ty = r.y + (r.height - fs) / 2.0f - 1.0f;
    TD(F_BOLD, text, tx + 1.0f, ty + 1.5f, fs, Fade(WHITE, 0.8f));
    TD(F_BOLD, text, tx, ty, fs, (Color) { 130, 84, 50, 255 });
}

/* Quan co: grow > 0 de ve vien/ngoai phong (dung cho logo) */
static void DrawPieceG(CellState st, float cx, float cy, float size, Color col, float thickness, float grow) {
    if (st == _X) {
        float d = size * 0.28f;
        float th = thickness + grow * 2.0f;
        Vector2 a = { cx - d, cy - d }, b = { cx + d, cy + d };
        Vector2 c = { cx + d, cy - d }, e = { cx - d, cy + d };
        DrawLineEx(a, b, th, col);
        DrawLineEx(c, e, th, col);
        DrawCircleV(a, th * 0.5f, col);
        DrawCircleV(b, th * 0.5f, col);
        DrawCircleV(c, th * 0.5f, col);
        DrawCircleV(e, th * 0.5f, col);
    }
    else if (st == _Y) {
        float rIn = size * 0.19f - grow;
        float rOut = size * 0.31f + grow;
        if (rIn < 0.0f) rIn = 0.0f;
        if (grow == 0.0f) DrawCircleV((Vector2) { cx, cy }, rIn, Fade(col, 0.09f));
        DrawRing((Vector2) { cx, cy }, rIn, rOut, 0.0f, 360.0f, 48, col);
    }
}

static void DrawPieceSymbol(CellState st, float cx, float cy, float size, Color col, float thickness) {
    DrawPieceG(st, cx, cy, size, col, thickness, 0.0f);
}

static void DrawLogoPiece(CellState st, float cx, float cy, float size, Color col) {
    float th = size * 0.14f;
    DrawPieceG(st, cx + 1.5f, cy + 3.5f, size, Fade(PALETTE_SHADOW_BASE, 0.28f), th, 3.0f);
    DrawPieceG(st, cx, cy, size, PALETTE_OUTLINE, th, 3.5f);
    DrawPieceG(st, cx, cy, size, col, th, 0.0f);
}

static void DrawHeaderBanner(const char* subtitle) {
    const char* title = "CARO GAME";
    float fs = 52.0f;
    float tw = TW(F_BOLD, title, fs);
    float x = SCREEN_W / 2.0f - tw / 2.0f;
    float y = 12.0f;

    /* Trang tri X / O quanh logo */
    DrawLogoPiece(_X, x - 28.0f, y + 22.0f, 70.0f, PLAYER_COLORS[0]);
    DrawLogoPiece(_Y, x + tw + 32.0f, y + 34.0f, 66.0f, PLAYER_COLORS[1]);
    DrawLogoPiece(_Y, x - 4.0f, y + 56.0f, 34.0f, PLAYER_COLORS[1]);
    DrawLogoPiece(_X, x + tw + 6.0f, y + 6.0f, 34.0f, PLAYER_COLORS[0]);

    /* Chu logo: bong + vien kem + mau chinh */
    TD(F_BOLD, title, x + 2.0f, y + 5.0f, fs, Fade(PALETTE_SHADOW_BASE, 0.30f));
    for (int i = 0; i < 12; i++) {
        float ang = i * (2.0f * PI / 12.0f);
        TD(F_BOLD, title, x + cosf(ang) * 3.2f, y + sinf(ang) * 3.2f, fs, PALETTE_OUTLINE);
    }
    TD(F_BOLD, title, x, y, fs, PLAYER_COLORS[0]);

    if (subtitle && subtitle[0] != '\0') {
        float sw = TW(F_REG, subtitle, 16.0f);
        TD(F_REG, subtitle, SCREEN_W / 2.0f - sw / 2.0f, y + 74.0f, 16.0f, PALETTE_TEXT_SUB);
    }
}

static void DrawCenteredText(Font f, const char* t, float cx, float y, float size, Color c) {
    TD(f, t, cx - TW(f, t, size) / 2.0f, y, size, c);
}

static float Hash1(float n) {
    float v = sinf(n * 12.9898f) * 43758.5453f;
    return v - floorf(v);
}

static void DrawVignette(void) {
    Color sh = PALETTE_SHADOW_BASE;
    DrawRectangleGradientV(0, 0, SCREEN_W, 70, Fade(sh, 0.10f), Fade(sh, 0.0f));
    DrawRectangleGradientV(0, SCREEN_H - 90, SCREEN_W, 90, Fade(sh, 0.0f), Fade(sh, 0.12f));
    DrawRectangleGradientH(0, 0, 70, SCREEN_H, Fade(sh, 0.09f), Fade(sh, 0.0f));
    DrawRectangleGradientH(SCREEN_W - 70, 0, 70, SCREEN_H, Fade(sh, 0.0f), Fade(sh, 0.09f));
}

/* Nen giay kem, tuy chon co X/O troi nhe o cac man hinh menu */
static void DrawBackdrop(bool floating) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, PALETTE_BG, PALETTE_BG_BOTTOM);
    if (floating) {
        float t = (float)GetTime();
        for (int i = 0; i < 16; i++) {
            float sx = Hash1(i * 3.1f) * SCREEN_W;
            float sp = 10.0f + Hash1(i * 7.7f) * 16.0f;
            float sz = 34.0f + Hash1(i * 5.3f) * 40.0f;
            float y = fmodf(Hash1(i * 1.7f) * (SCREEN_H + 120.0f) + t * sp, SCREEN_H + 120.0f) - 60.0f;
            float x = sx + sinf(t * 0.5f + i) * 14.0f;
            bool isX = (i % 2 == 0);
            Color base = isX ? PLAYER_COLORS[0] : PLAYER_COLORS[1];
            DrawPieceG(isX ? _X : _Y, x, y, sz, Mix(PALETTE_BG_BOTTOM, base, 0.13f), sz * 0.14f, 0.0f);
        }
    }
    DrawVignette();
}

static void DrawConfetti(float t) {
    static const int palette[4] = { 0, 1, 2, 3 };
    int boardPx = BOARD_SIZE * BOARD_CELL;
    for (int i = 0; i < 70; i++) {
        float x0 = BOARD_OX + Hash1(i * 2.3f) * boardPx;
        float sp = 70.0f + Hash1(i * 4.1f) * 90.0f;
        float y = fmodf(t * sp + Hash1(i * 9.2f) * boardPx, boardPx + 60.0f) - 30.0f + BOARD_OY;
        float x = x0 + sinf(t * 2.0f + i) * 12.0f;
        float w = 5.0f + Hash1(i * 6.6f) * 5.0f;
        Color c = PLAYER_COLORS[palette[i % 4]];
        DrawRectanglePro((Rectangle) { x, y, w, w * 0.6f }, (Vector2) { w / 2.0f, w * 0.3f }, t * 180.0f + i * 40.0f, Fade(c, 0.85f));
    }
}

static GameState s_prevState = STATE_MENU;
static double    s_overStart = 0.0;

/* ============================================================
 *  BAN CO + QUAN CO
 * ============================================================ */
static int    s_prevMoveCount = 0;
static double s_animStart = -100.0;

static void DrawBoardAndPieces(Vector2 mousePos) {
    int boardPx = BOARD_SIZE * BOARD_CELL;
    double now = GetTime();

    /* Khung go ngoai */
    Rectangle outerFrame = {
        (float)BOARD_OX - 14.0f, (float)BOARD_OY - 14.0f,
        (float)boardPx + 28.0f,  (float)boardPx + 28.0f
    };
    DrawSoftShadow(outerFrame, 0.03f);
    DrawRectangleRounded(outerFrame, 0.03f, 12, PALETTE_WOOD_BODY);
    for (float gy = outerFrame.y + 6.0f; gy < outerFrame.y + outerFrame.height - 6.0f; gy += 5.0f) {
        int a = 12 + (int)(10.0f * (0.5f + 0.5f * sinf(gy * 0.9f)));
        DrawLine((int)outerFrame.x + 8, (int)gy, (int)(outerFrame.x + outerFrame.width) - 8, (int)gy,
            (Color) {
            154, 123, 86, (unsigned char)a
        });
    }
    DrawRectangleRoundedLinesEx(outerFrame, 0.03f, 12, 2.0f, PALETTE_WOOD_FRAME);
    DrawRectangleLinesEx((Rectangle) { (float)BOARD_OX - 5.0f, (float)BOARD_OY - 5.0f, (float)boardPx + 10.0f, (float)boardPx + 10.0f },
        2.0f, Fade(PALETTE_WOOD_DARK, 0.45f));

    /* Mat ban co */
    DrawRectangle(BOARD_OX, BOARD_OY, boardPx, boardPx, PALETTE_BOARD_BG);
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++)
            if ((r + c) % 2 == 1)
                DrawRectangle(BOARD_OX + c * BOARD_CELL, BOARD_OY + r * BOARD_CELL, BOARD_CELL, BOARD_CELL, Fade(PALETTE_WOOD_BODY, 0.12f));
    DrawRectangleGradientV(BOARD_OX, BOARD_OY, boardPx, 10, Fade(PALETTE_SHADOW_BASE, 0.16f), Fade(PALETTE_SHADOW_BASE, 0.0f));
    DrawRectangleGradientH(BOARD_OX, BOARD_OY, 10, boardPx, Fade(PALETTE_SHADOW_BASE, 0.12f), Fade(PALETTE_SHADOW_BASE, 0.0f));

    /* Hieu ung khi thang */
    float pulse = Pulse(5.0f);
    if (g_game.isWinning && win_len >= WIN_LEN) {
        for (int i = 0; i < win_len; i++) {
            DrawRectangleRounded((Rectangle) {
                (float)(BOARD_OX + win_c[i] * BOARD_CELL + 1), (float)(BOARD_OY + win_r[i] * BOARD_CELL + 1),
                    (float)(BOARD_CELL - 2), (float)(BOARD_CELL - 2)
            }, 0.2f, 6,
                Fade(PALETTE_WIN_BG, 0.75f + 0.25f * pulse));
        }
    }

    /* Luoi */
    for (int i = 0; i <= BOARD_SIZE; i++) {
        int posX = BOARD_OX + i * BOARD_CELL;
        int posY = BOARD_OY + i * BOARD_CELL;
        DrawLine(posX, BOARD_OY, posX, BOARD_OY + boardPx, PALETTE_GRID);
        DrawLine(BOARD_OX, posY, BOARD_OX + boardPx, posY, PALETTE_GRID);
    }
    DrawRectangleLinesEx((Rectangle) { (float)BOARD_OX, (float)BOARD_OY, (float)boardPx, (float)boardPx }, 1.5f, PALETTE_WOOD_FRAME);

    /* Hover chuot + quan ma (xem truoc) */
    Color cP1 = PLAYER_COLORS[g_game.settings.color_P1 % 4];
    Color cP2 = PLAYER_COLORS[g_game.settings.color_P2 % 4];

    int hoverC = (int)floorf((mousePos.x - BOARD_OX) / BOARD_CELL);
    int hoverR = (int)floorf((mousePos.y - BOARD_OY) / BOARD_CELL);
    bool humanTurn = (!g_game.isVsAI) || (g_game.currentTurn == _X);
    if (g_game.state == STATE_PLAYING && !g_game.isWinning && humanTurn &&
        valid(hoverR, hoverC) && g_game.board[hoverR][hoverC] == EMPTY) {
        float hx = (float)(BOARD_OX + hoverC * BOARD_CELL);
        float hy = (float)(BOARD_OY + hoverR * BOARD_CELL);
        DrawRectangleRounded((Rectangle) { hx + 2.0f, hy + 2.0f, BOARD_CELL - 4.0f, BOARD_CELL - 4.0f }, 0.25f, 6, PALETTE_HOVER_CELL);
        Color base = (g_game.currentTurn == _X) ? cP1 : cP2;
        DrawPieceSymbol(g_game.currentTurn, hx + BOARD_CELL * 0.5f, hy + BOARD_CELL * 0.5f,
            (float)BOARD_CELL, Mix((Color) { 253, 238, 170, 255 }, base, 0.38f), 4.2f);
    }

    /* Con tro ban phim */
    if (g_game.state == STATE_PLAYING && valid(g_game.CursorY, g_game.CursorX)) {
        DrawRectangleRoundedLinesEx((Rectangle) {
            (float)(BOARD_OX + g_game.CursorX * BOARD_CELL + 2), (float)(BOARD_OY + g_game.CursorY * BOARD_CELL + 2),
                (float)(BOARD_CELL - 4), (float)(BOARD_CELL - 4)
        }, 0.25f, 6, 2.4f,
            Fade(PALETTE_WOOD_DARK, 0.75f + 0.25f * pulse));
    }

    /* Nuoc di cuoi */
    int lastR = -1, lastC = -1;
    if (move_count > 0) {
        lastR = hist_r[move_count - 1];
        lastC = hist_c[move_count - 1];
        if (valid(lastR, lastC)) {
            float lx = (float)(BOARD_OX + lastC * BOARD_CELL);
            float ly = (float)(BOARD_OY + lastR * BOARD_CELL);
            DrawRectangleRounded((Rectangle) { lx + 2.0f, ly + 2.0f, BOARD_CELL - 4.0f, BOARD_CELL - 4.0f }, 0.25f, 6, PALETTE_HOVER_CELL);
            DrawRectangleRoundedLinesEx((Rectangle) { lx + 3.0f, ly + 3.0f, BOARD_CELL - 6.0f, BOARD_CELL - 6.0f },
                0.25f, 6, 2.0f, Fade(PLAYER_COLORS[0], 0.65f + 0.35f * pulse));
        }
    }

    /* Dai sang duong thang (nam duoi quan co) */
    Vector2 pStart = { 0 }, pEnd = { 0 };
    bool showWin = g_game.isWinning && win_len >= WIN_LEN;
    if (showWin) {
        pStart = (Vector2){ BOARD_OX + win_c[0] * BOARD_CELL + BOARD_CELL * 0.5f,
                             BOARD_OY + win_r[0] * BOARD_CELL + BOARD_CELL * 0.5f };
        pEnd = (Vector2){ BOARD_OX + win_c[win_len - 1] * BOARD_CELL + BOARD_CELL * 0.5f,
                           BOARD_OY + win_r[win_len - 1] * BOARD_CELL + BOARD_CELL * 0.5f };
        Color band = Mix(PALETTE_BOARD_BG, PALETTE_WIN_LINE, 0.22f + 0.07f * pulse);
        DrawLineEx(pStart, pEnd, 24.0f, band);
        DrawCircleV(pStart, 12.0f, band);
        DrawCircleV(pEnd, 12.0f, band);
    }

    /* Hieu ung "nay" cho quan vua dat */
    if (move_count != s_prevMoveCount) {
        s_animStart = (move_count > s_prevMoveCount) ? now : -100.0;
        s_prevMoveCount = move_count;
    }
    float popScale = 1.0f;
    float tAnim = (float)((now - s_animStart) / 0.24);
    if (tAnim >= 0.0f && tAnim < 1.0f) {
        popScale = EaseOutBack(tAnim);
        if (popScale < 0.05f) popScale = 0.05f;
    }

    /* Quan X / O */
    const Color pieceShadow = { 231, 222, 206, 255 };
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            CellState st = g_game.board[r][c];
            if (st == EMPTY) continue;

            float cx = BOARD_OX + c * BOARD_CELL + BOARD_CELL * 0.5f;
            float cy = BOARD_OY + r * BOARD_CELL + BOARD_CELL * 0.5f;
            Color col = (st == _X) ? cP1 : cP2;
            float sc = (r == lastR && c == lastC) ? popScale : 1.0f;
            float size = BOARD_CELL * sc;

            DrawPieceSymbol(st, cx + 1.5f, cy + 2.0f, size, pieceShadow, 4.2f * sc);
            DrawPieceSymbol(st, cx, cy, size, col, 4.4f * sc);
        }
    }

    /* Duong noi manh o tren cung */
    if (showWin) {
        DrawLineEx(pStart, pEnd, 3.5f, Fade(PALETTE_WIN_LINE, 0.70f));
    }
}

/* ============================================================
 *  PANEL BEN PHAI
 * ============================================================ */
static void DrawSidePanel(Vector2 mousePos, UIButton panelBtns[5], const char* statusMsg, Color statusColor) {
    float px = (float)PANEL_X;
    float py = (float)PANEL_Y;
    float pw = (float)PANEL_W;

    Color cP1 = PLAYER_COLORS[g_game.settings.color_P1 % 4];
    Color cP2 = PLAYER_COLORS[g_game.settings.color_P2 % 4];

    /* 1. Bang hieu tieu de */
    DrawPlaque((Rectangle) { px, py, pw, 62.0f }, "CARO GAME", 26.0f);

    /* 2. The luot di & tran dau */
    Rectangle turnCard = { px, py + 76.0f, pw, 182.0f };
    DrawCardBox(turnCard, 0.08f, PALETTE_CARD, PALETTE_WOOD_FRAME);

    TD(F_BOLD, "Player Turn", px + 18.0f, turnCard.y + 12.0f, 16.0f, PALETTE_TEXT_MAIN);

    bool isXTurn = (g_game.currentTurn == _X);
    Color turnCol = isXTurn ? cP1 : cP2;
    DrawRectangleRounded((Rectangle) { px + 8.0f, turnCard.y + 36.0f, 4.0f, 48.0f }, 1.0f, 6, turnCol);
    DrawPieceSymbol(isXTurn ? _X : _Y, px + 36.0f, turnCard.y + 60.0f, 38.0f, turnCol, 3.6f);

    const char* mainTurn = isXTurn ? "Player 1 (X)" : (g_game.isVsAI ? "AI Bot (O)" : "Player 2 (O)");
    TD(F_BOLD, mainTurn, px + 64.0f, turnCard.y + 38.0f, 22.0f, PALETTE_TEXT_MAIN);
    TD(F_REG, isXTurn ? "X turn" : "O turn", px + 64.0f, turnCard.y + 64.0f, 15.0f, PALETTE_TEXT_SUB);

    DrawLine((int)px + 16, (int)turnCard.y + 92, (int)(px + pw - 16), (int)turnCard.y + 92, PALETTE_GRID);

    const char* mc = TextFormat("%d", move_count);
    TD(F_REG, "Move Counter", px + 18.0f, turnCard.y + 102.0f, 16.0f, PALETTE_TEXT_SUB);
    TD(F_BOLD, mc, px + pw - 18.0f - TW(F_BOLD, mc, 17.0f), turnCard.y + 102.0f, 17.0f, PALETTE_TEXT_MAIN);

    TD(F_REG, "Timer", px + 18.0f, turnCard.y + 126.0f, 16.0f, PALETTE_TEXT_SUB);
    if (g_game.settings.TurnTimeOut <= 0) {
        TD(F_BOLD, "Unlimited", px + pw - 18.0f - TW(F_BOLD, "Unlimited", 16.0f), turnCard.y + 126.0f, 16.0f, PALETTE_WIN_LINE);
    }
    else {
        bool low = (g_game.remainTime <= 5.0f);
        Color tCol = low ? PLAYER_COLORS[0] : PALETTE_TEXT_MAIN;
        const char* tStr = TextFormat("%.1fs", g_game.remainTime);
        TD(F_BOLD, tStr, px + pw - 18.0f - TW(F_BOLD, tStr, 17.0f), turnCard.y + 126.0f, 17.0f, tCol);

        float frac = g_game.remainTime / (float)g_game.settings.TurnTimeOut;
        if (frac < 0.0f) frac = 0.0f;
        if (frac > 1.0f) frac = 1.0f;
        Rectangle track = { px + 18.0f, turnCard.y + 148.0f, pw - 36.0f, 4.0f };
        DrawRectangleRounded(track, 1.0f, 6, PALETTE_GRID);
        if (frac > 0.0f) {
            DrawRectangleRounded((Rectangle) { track.x, track.y, track.width* frac, track.height }, 1.0f, 6,
                low ? PLAYER_COLORS[0] : PLAYER_COLORS[1]);
        }
    }

    TD(F_REG, "Mode", px + 18.0f, turnCard.y + 156.0f, 16.0f, PALETTE_TEXT_SUB);
    const char* mStr = g_game.isVsAI ? "PVE (AI)" : "PVP (2P)";
    TD(F_BOLD, mStr, px + pw - 18.0f - TW(F_BOLD, mStr, 16.0f), turnCard.y + 156.0f, 16.0f, PALETTE_TEXT_MAIN);

    /* 3. The thao tac nhanh */
    Rectangle actionCard = { px, py + 272.0f, pw, 176.0f };
    DrawCardBox(actionCard, 0.08f, PALETTE_CARD, PALETTE_WOOD_FRAME);

    for (int i = 0; i < 5; i++) {
        panelBtns[i].hovered = CheckCollisionPointRec(mousePos, panelBtns[i].rect);
        DrawWoodButton(panelBtns[i].rect, panelBtns[i].label, false, panelBtns[i].hovered, PLAYER_COLORS[0]);
    }

    /* 4. The nguoi choi & trang thai */
    Rectangle infoCard = { px, py + 462.0f, pw, 138.0f };
    DrawCardBox(infoCard, 0.08f, PALETTE_CARD, PALETTE_WOOD_FRAME);

    DrawPieceSymbol(_X, px + 28.0f, infoCard.y + 24.0f, 24.0f, cP1, 2.8f);
    TD(F_BOLD, "Player 1 (X)", px + 46.0f, infoCard.y + 14.0f, 17.0f, PALETTE_TEXT_MAIN);
    const char* snd = g_game.settings.SoundEnabled ? "Sound: ON" : "Sound: OFF";
    TD(F_REG, snd, px + pw - 16.0f - TW(F_REG, snd, 15.0f), infoCard.y + 16.0f, 15.0f, PALETTE_TEXT_SUB);

    DrawPieceSymbol(_Y, px + 28.0f, infoCard.y + 52.0f, 24.0f, cP2, 2.8f);
    TD(F_BOLD, g_game.isVsAI ? "AI Bot (O)" : "Player 2 (O)", px + 46.0f, infoCard.y + 42.0f, 17.0f, PALETTE_TEXT_MAIN);

    DrawLine((int)px + 16, (int)infoCard.y + 76, (int)(px + pw - 16), (int)infoCard.y + 76, PALETTE_GRID);
    TD(F_REG, "Click/Enter: Move | WASD/Arrows | ESC: Pause", px + 16.0f, infoCard.y + 84.0f, 14.0f, PALETTE_TEXT_SUB);

    if (statusMsg && statusMsg[0] != '\0') {
        TD(F_BOLD, statusMsg, px + 16.0f, infoCard.y + 108.0f, 15.0f, statusColor);
    }
}

/* ============================================================
 *  HOP THOAI LUU / TAI
 * ============================================================ */
static void DrawFileModal(bool isSaving, const char* buf) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color) { 54, 43, 36, 115 });
    Rectangle box = { SCREEN_W / 2.0f - 250.0f, SCREEN_H / 2.0f - 90.0f, 500.0f, 180.0f };
    DrawCardBox(box, 0.10f, PALETTE_CARD, PALETTE_WOOD_FRAME);

    TD(F_BOLD, isSaving ? "SAVE GAME" : "LOAD GAME", box.x + 24.0f, box.y + 16.0f, 24.0f, PALETTE_TEXT_MAIN);
    TD(F_REG, "Enter file name (e.g. save1.txt) and press Enter:", box.x + 24.0f, box.y + 50.0f, 16.0f, PALETTE_TEXT_SUB);

    Rectangle inputBox = { box.x + 24.0f, box.y + 78.0f, box.width - 48.0f, 42.0f };
    DrawRectangleRounded(inputBox, 0.20f, 8, PALETTE_BOARD_BG);
    DrawRectangleRoundedLinesEx(inputBox, 0.20f, 8, 2.0f, PALETTE_WOOD_DARK);

    float innerW = inputBox.width - 24.0f;
    float textW = TW(F_REG, buf, 20.0f);
    float shift = (textW + 4.0f > innerW) ? (innerW - textW - 4.0f) : 0.0f;

    BeginScissorMode((int)inputBox.x + 6, (int)inputBox.y + 2, (int)inputBox.width - 12, (int)inputBox.height - 4);
    TD(F_REG, buf, inputBox.x + 12.0f + shift, inputBox.y + 10.0f, 20.0f, PALETTE_TEXT_MAIN);
    if (((int)(GetTime() * 2.0)) % 2 == 0) {
        DrawRectangle((int)(inputBox.x + 12.0f + shift + textW + 2.0f), (int)inputBox.y + 9, 2, 24, PLAYER_COLORS[0]);
    }
    EndScissorMode();

    TD(F_REG, "Enter: Confirm   |   ESC: Cancel", box.x + 24.0f, box.y + 136.0f, 15.0f, PALETTE_TEXT_SUB);
}

/* ============================================================
 *  MAN HINH CHINH
 * ============================================================ */
static void DrawSettingRow(Rectangle r, const char* label, const char* value, bool selected, bool hovered, Color accent, bool hasSwatch, Color swatch) {
    Rectangle b = DrawButtonBody(r, selected, hovered, accent);
    float fs = 19.0f;
    float ty = b.y + (b.height - fs) / 2.0f - 1.0f;
    TD(F_BOLD, label, b.x + 30.0f, ty, fs, PALETTE_TEXT_MAIN);
    TD(F_BOLD, ":", b.x + 178.0f, ty, fs, PALETTE_TEXT_MAIN);
    TD(F_BOLD, value, b.x + 196.0f, ty, fs, PALETTE_TEXT_MAIN);
    if (hasSwatch) {
        DrawCircleV((Vector2) { b.x + b.width - 34.0f, b.y + b.height / 2.0f }, 10.0f, PALETTE_OUTLINE);
        DrawCircleV((Vector2) { b.x + b.width - 34.0f, b.y + b.height / 2.0f }, 8.0f, swatch);
    }
}

static void DrawInfoLine(Rectangle card, float y, float labelX, float valueX, const char* label, const char* value, Color col) {
    TD(F_BOLD, label, card.x + labelX, card.y + y, 19.0f, col);
    TD(F_BOLD, value, card.x + valueX, card.y + y, 19.0f, col);
}

void DrawCaroScreen(Vector2 mousePos, bool mousePressed,
    bool isPromptingFile, bool isSavingFile,
    const char* fileInputBuf, const char* statusMsg,
    Color statusColor, UIButton panelBtns[5]) {
    (void)mousePressed;
    DrawBackdrop(g_game.state != STATE_PLAYING && g_game.state != STATE_GAMEOVER && g_game.state != STATE_PAUSE);

    Color accent = PLAYER_COLORS[0];

    switch (g_game.state) {
    case STATE_MENU: {
        DrawHeaderBanner("15x15 CLASSIC BOARD GAME");

        Rectangle menuCard = { SCREEN_W / 2.0f - 190.0f, 118.0f, 380.0f, 426.0f };
        DrawCardBox(menuCard, 0.06f, PALETTE_CARD, PALETTE_WOOD_FRAME);

        const char* items[MENU_ITEMS] = { "1 Player (vs AI)", "2 Players (PVP)", "Load Game", "Settings", "Tutorial", "About", "Exit" };
        for (int i = 0; i < MENU_ITEMS; i++) {
            Rectangle r = UIMenuItemRect(i);
            bool hov = CheckCollisionPointRec(mousePos, r);
            DrawWoodButton(r, items[i], i == g_game.menuIndex, hov, accent);
        }

        DrawCenteredText(F_REG, "W/S or Up/Down: Select   |   Enter / Click: Confirm", SCREEN_W / 2.0f, 564.0f, 16.0f, PALETTE_TEXT_SUB);
        if (statusMsg && statusMsg[0] != '\0') {
            DrawCenteredText(F_BOLD, statusMsg, SCREEN_W / 2.0f, 592.0f, 17.0f, statusColor);
        }
        break;
    }
    case STATE_PLAY_MODE: {
        DrawHeaderBanner("CHOOSE GAME MODE");

        Rectangle modeCard = { SCREEN_W / 2.0f - 210.0f, 155.0f, 420.0f, 210.0f };
        DrawCardBox(modeCard, 0.08f, PALETTE_CARD, PALETTE_WOOD_FRAME);

        const char* modes[2] = { "PVP (2 Players)", "PVE (Play vs AI)" };
        for (int i = 0; i < 2; i++) {
            Rectangle r = { modeCard.x + 40.0f, modeCard.y + 34.0f + i * 76.0f, modeCard.width - 80.0f, 54.0f };
            bool hov = CheckCollisionPointRec(mousePos, r);
            DrawWoodButton(r, modes[i], i == g_game.menuIndex, hov, accent);
        }

        DrawCenteredText(F_REG, "Enter / Click: Start   |   ESC: Back", SCREEN_W / 2.0f, 393.0f, 16.0f, PALETTE_TEXT_SUB);
        break;
    }
    case STATE_SETTINGS: {
        DrawHeaderBanner("SETTINGS");

        Rectangle setCard = { SCREEN_W / 2.0f - 245.0f, 116.0f, 490.0f, 426.0f };
        DrawCardBox(setCard, 0.06f, PALETTE_CARD, PALETTE_WOOD_FRAME);

        const char* colors[4] = { "Terracotta", "Teal", "Forest Green", "Amber" };
        const char* labels[6] = { "Sound", "P1 (X) Keys", "P2 (O) Keys", "Turn Timer", "P1 (X) Color", "P2 (O) Color" };
        char vals[6][32];
        snprintf(vals[0], sizeof(vals[0]), "%s", g_game.settings.SoundEnabled ? "ON" : "OFF");
        snprintf(vals[1], sizeof(vals[1]), "%s", g_game.settings.P1_control == KEYSET_WASD ? "WASD" : "ARROWS");
        snprintf(vals[2], sizeof(vals[2]), "%s", g_game.settings.P2_control == KEYSET_WASD ? "WASD" : "ARROWS");
        if (g_game.settings.TurnTimeOut <= 0)
            snprintf(vals[3], sizeof(vals[3]), "Unlimited");
        else
            snprintf(vals[3], sizeof(vals[3]), "%d sec", g_game.settings.TurnTimeOut);
        snprintf(vals[4], sizeof(vals[4]), "%s", colors[g_game.settings.color_P1 % 4]);
        snprintf(vals[5], sizeof(vals[5]), "%s", colors[g_game.settings.color_P2 % 4]);

        for (int i = 0; i < 6; i++) {
            Rectangle r = { setCard.x + 32.0f, setCard.y + 22.0f + i * 64.0f, setCard.width - 64.0f, 48.0f };
            bool hov = CheckCollisionPointRec(mousePos, r);
            bool sw = (i == 4 || i == 5);
            Color swCol = (i == 4) ? PLAYER_COLORS[g_game.settings.color_P1 % 4] : PLAYER_COLORS[g_game.settings.color_P2 % 4];
            DrawSettingRow(r, labels[i], vals[i], i == g_game.menuIndex, hov, PLAYER_COLORS[1], sw, swCol);
        }

        DrawCenteredText(F_REG, "A/D or Left/Right / Click: Change   |   ESC: Back", SCREEN_W / 2.0f, 564.0f, 16.0f, PALETTE_TEXT_SUB);
        break;
    }
    case STATE_ABOUT: {
        DrawHeaderBanner("ABOUT PROJECT");

        Rectangle card = { SCREEN_W / 2.0f - 290.0f, 120.0f, 580.0f, 350.0f };
        DrawCardBox(card, 0.06f, PALETTE_CARD, PALETTE_WOOD_FRAME);

        TD(F_BOLD, "CARO GAME - CSLT KHTN TP.HCM (K2026)", card.x + 36.0f, card.y + 24.0f, 21.0f, PLAYER_COLORS[0]);
        DrawLine((int)card.x + 36, (int)card.y + 58, (int)(card.x + card.width - 36), (int)card.y + 58, PALETTE_GRID);

        DrawInfoLine(card, 72.0f, 50.0f, 340.0f, "1. Phan Duc Anh", "- 26120015", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 109.0f, 50.0f, 340.0f, "2. Tran Dang Khoa", "- 26120187", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 146.0f, 50.0f, 340.0f, "3. Nguyen Thanh Tai", "- 26120370", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 183.0f, 50.0f, 340.0f, "4. Doan Ngoc Huy Hoang", "- 26120114", PALETTE_TEXT_MAIN);

        DrawLine((int)card.x + 36, (int)card.y + 226, (int)(card.x + card.width - 36), (int)card.y + 226, PALETTE_GRID);
        TD(F_BOLD, "Instructor: Thay Truong Toan Thinh", card.x + 50.0f, card.y + 240.0f, 20.0f, PLAYER_COLORS[1]);
        DrawCenteredText(F_REG, "Press Enter, ESC or Click to go back", card.x + card.width / 2.0f, card.y + 298.0f, 17.0f, PALETTE_TEXT_SUB);
        break;
    }
    case STATE_TUTORIAL: {
        DrawHeaderBanner("TUTORIAL & RULES");

        Rectangle card = { SCREEN_W / 2.0f - 315.0f, 120.0f, 630.0f, 365.0f };
        DrawCardBox(card, 0.06f, PALETTE_CARD, PALETTE_WOOD_FRAME);

        TD(F_BOLD, "Rule: Connect 5 stones in a row (horizontal, vertical, diagonal) to win.", card.x + 30.0f, card.y + 26.0f, 19.0f, PLAYER_COLORS[0]);
        DrawLine((int)card.x + 30, (int)card.y + 62, (int)(card.x + card.width - 30), (int)card.y + 62, PALETTE_GRID);

        DrawInfoLine(card, 78.0f, 42.0f, 230.0f, "- Move cursor", ": WASD or Arrow Keys", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 114.0f, 42.0f, 230.0f, "- Place stone", ": Left Click, Enter or Space", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 150.0f, 42.0f, 230.0f, "- In-game actions", ": Z (Undo), H (Hint), R (Restart)", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 186.0f, 42.0f, 230.0f, "- Save / Load", ": L (Save game), T (Load game)", PALETTE_TEXT_MAIN);
        DrawInfoLine(card, 222.0f, 42.0f, 230.0f, "- Pause / Audio", ": ESC (Pause), M (Mute/Unmute)", PALETTE_TEXT_MAIN);

        DrawCenteredText(F_REG, "Press Enter, ESC or Click to go back", card.x + card.width / 2.0f, card.y + 312.0f, 17.0f, PALETTE_TEXT_SUB);
        break;
    }
    case STATE_PLAYING:
    case STATE_GAMEOVER: {
        DrawBoardAndPieces(mousePos);
        DrawSidePanel(mousePos, panelBtns, statusMsg, statusColor);

        if (g_game.state == STATE_GAMEOVER) {
            if (s_prevState != STATE_GAMEOVER) s_overStart = GetTime();
            float since = (float)(GetTime() - s_overStart);
            if (g_game.winner != EMPTY) DrawConfetti(since);
            float ease = since >= 0.4f ? 1.0f : 1.0f - powf(1.0f - since / 0.4f, 3.0f);

            Rectangle banner = { (float)BOARD_OX + 40.0f, (float)BOARD_OY + 210.0f - (1.0f - ease) * 50.0f, (float)(BOARD_SIZE * BOARD_CELL - 80), 170.0f };
            DrawCardBox(banner, 0.12f, (Color) { 255, 253, 248, 248 }, PALETTE_WOOD_DARK);

            const char* endText = "DRAW GAME!";
            Color endCol = PALETTE_TEXT_MAIN;
            if (g_game.winner == _X) {
                endText = "PLAYER 1 (X) WINS!";
                endCol = PLAYER_COLORS[g_game.settings.color_P1 % 4];
            }
            else if (g_game.winner == _Y) {
                endText = g_game.isVsAI ? "AI BOT (O) WINS!" : "PLAYER 2 (O) WINS!";
                endCol = PLAYER_COLORS[g_game.settings.color_P2 % 4];
            }

            DrawCenteredText(F_BOLD, endText, banner.x + banner.width / 2.0f + 1.0f, banner.y + 24.0f, 30.0f, Fade(PALETTE_SHADOW_BASE, 0.25f));
            DrawCenteredText(F_BOLD, endText, banner.x + banner.width / 2.0f, banner.y + 22.0f, 30.0f, endCol);

            Rectangle btnAgain = { banner.x + 55.0f, banner.y + 86.0f, 210.0f, 48.0f };
            Rectangle btnMenu = { banner.x + banner.width - 265.0f, banner.y + 86.0f, 210.0f, 48.0f };
            DrawWoodButton(btnAgain, "Play Again", g_game.menuIndex == 0, CheckCollisionPointRec(mousePos, btnAgain), PLAYER_COLORS[2]);
            DrawWoodButton(btnMenu, "Main Menu", g_game.menuIndex == 1, CheckCollisionPointRec(mousePos, btnMenu), PLAYER_COLORS[1]);
        }
        break;
    }
    case STATE_PAUSE: {
        DrawBoardAndPieces(mousePos);
        DrawSidePanel(mousePos, panelBtns, statusMsg, statusColor);
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color) { 54, 43, 36, 105 });

        Rectangle pBox = { SCREEN_W / 2.0f - 180.0f, 180.0f, 360.0f, 310.0f };
        DrawCardBox(pBox, 0.08f, PALETTE_CARD, PALETTE_WOOD_FRAME);
        DrawCenteredText(F_BOLD, "PAUSED", pBox.x + pBox.width / 2.0f, pBox.y + 20.0f, 30.0f, PALETTE_TEXT_MAIN);
        DrawLine((int)pBox.x + 50, (int)pBox.y + 62, (int)(pBox.x + pBox.width - 50), (int)pBox.y + 62, PALETTE_GRID);

        const char* pItems[3] = { "Resume", "Restart", "Main Menu" };
        for (int i = 0; i < 3; i++) {
            Rectangle r = { pBox.x + 50.0f, pBox.y + 80.0f + i * 68.0f, 260.0f, 48.0f };
            bool hov = CheckCollisionPointRec(mousePos, r);
            DrawWoodButton(r, pItems[i], i == g_game.menuIndex, hov, accent);
        }
        break;
    }
    default:
        break;
    }

    if (isPromptingFile) {
        DrawFileModal(isSavingFile, fileInputBuf);
    }
    s_prevState = g_game.state;
}
