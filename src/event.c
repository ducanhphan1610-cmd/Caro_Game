#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "event.h"
#include "board.h"
#include "rules.h"
#include "ai.h"
#include "ui.h"

#define COL_OK   (Color){  21, 128,  61, 255 }
#define COL_ERR  (Color){ 194,  65,  12, 255 }
#define COL_INFO (Color){  15, 118, 110, 255 }
#define COL_DRAW (Color){ 180,  83,   9, 255 }
#define COL_TEXT (Color){  54,  43,  36, 255 }

/* ---------- Trang thai chi dung trong file nay ---------- */
static UIButton panelBtns[5];
static bool  isPromptingFile = false;
static bool  isSavingFile = true;
static char  fileInputBuf[96];
static int   fileInputLen = 0;
static char  statusMsg[128];
static Color statusColor = { 54, 43, 36, 255 };

static void SetStatus(Color col, const char* msg) {
    snprintf(statusMsg, sizeof(statusMsg), "%s", msg);
    statusColor = col;
}

/* ---------- Doc phim va anh xa phim thanh hanh dong ---------- */
static RawKey ToRaw(int key) {
    switch (key) {
    case KEY_W: return RAW_W;       case KEY_A: return RAW_A;
    case KEY_S: return RAW_S;       case KEY_D: return RAW_D;
    case KEY_UP: return RAW_UP;     case KEY_DOWN: return RAW_DOWN;
    case KEY_LEFT: return RAW_LEFT; case KEY_RIGHT: return RAW_RIGHT;
    case KEY_ENTER: case KEY_KP_ENTER: case KEY_SPACE: return RAW_ENTER;
    case KEY_ESCAPE: return RAW_ESC;
    case KEY_Z: return RAW_Z;       case KEY_L: return RAW_L;
    case KEY_T: return RAW_T;       case KEY_H: return RAW_H;
    case KEY_R: return RAW_R;       case KEY_M: return RAW_M;
    default: return RAW_NONE;
    }
}

RawKey pollRawKey(void) {
    RawKey result = RAW_NONE;
    int key;
    while ((key = GetKeyPressed()) > 0)          /* lay phim hop le dau tien, bo phan con lai */
        if (result == RAW_NONE) result = ToRaw(key);

    if (result == RAW_NONE) {                    /* giu phim di chuyen thi lap lai */
        static const int rep[8] = { KEY_W, KEY_A, KEY_S, KEY_D, KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT };
        for (int i = 0; i < 8; i++)
            if (IsKeyPressedRepeat(rep[i])) { result = ToRaw(rep[i]); break; }
    }
    return result;
}

GameAction mapkeytoAction(RawKey key) {
    if (key == RAW_NONE)  return ACT_NONE;
    if (key == RAW_ENTER) return ACT_SELECT;
    if (key == RAW_ESC)   return ACT_BACK;
    if (key == RAW_Z)     return ACT_UNDO;
    if (key == RAW_L)     return ACT_SAVE;
    if (key == RAW_T)     return ACT_LOAD;
    if (key == RAW_H)     return ACT_HINT;
    if (key == RAW_R)     return ACT_RESTART;
    if (key == RAW_M)     return ACT_MUTE;

    if (g_game.state != STATE_PLAYING) {
        if (key == RAW_W || key == RAW_UP)    return ACT_UP;
        if (key == RAW_S || key == RAW_DOWN)  return ACT_DOWN;
        if (key == RAW_A || key == RAW_LEFT)  return ACT_LEFT;
        if (key == RAW_D || key == RAW_RIGHT) return ACT_RIGHT;
        return ACT_NONE;
    }

    ControlScheme activeScheme = (g_game.currentTurn == _X)
                                 ? g_game.settings.P1_control
                                 : g_game.settings.P2_control;
    if (activeScheme == KEYSET_WASD) {
        if (key == RAW_W) return ACT_UP;
        if (key == RAW_S) return ACT_DOWN;
        if (key == RAW_A) return ACT_LEFT;
        if (key == RAW_D) return ACT_RIGHT;
    } else {
        if (key == RAW_UP)    return ACT_UP;
        if (key == RAW_DOWN)  return ACT_DOWN;
        if (key == RAW_LEFT)  return ACT_LEFT;
        if (key == RAW_RIGHT) return ACT_RIGHT;
    }
    return ACT_NONE;
}

/* ---------- Nhap lieu chuot dung chung cho cac man hinh ---------- */
static Vector2 mousePos;
static bool    mouseClick;

/* Duyet cac nut (rect[i]): di chuot vao thi chon, bam thi tra ve chi so */
static int HoverClick(const Rectangle rects[], int n) {
    int clicked = -1;
    for (int i = 0; i < n; i++) {
        if (CheckCollisionPointRec(mousePos, rects[i])) {
            g_game.menuIndex = i;
            if (mouseClick) clicked = i;
        }
    }
    return clicked;
}

static void MoveMenu(GameAction act, int total) {
    if (act == ACT_UP)   g_game.menuIndex = (g_game.menuIndex - 1 + total) % total;
    if (act == ACT_DOWN) g_game.menuIndex = (g_game.menuIndex + 1) % total;
}

static void GoMenu(int index) {
    g_game.state = STATE_MENU;
    g_game.menuIndex = index;
}

/* ---------- Van co: tao van, dat quan, dem gio, goi may danh ---------- */
void startNewMatch(bool vsAI) {
    board_reset();
    g_game.currentTurn = _X;
    g_game.CursorX = BOARD_SIZE / 2;
    g_game.CursorY = BOARD_SIZE / 2;
    g_game.winner = EMPTY;
    g_game.isWinning = false;
    g_game.isVsAI = vsAI;
    g_game.aiSide = _Y;
    g_game.remainTime = (float)g_game.settings.TurnTimeOut;
    g_game.menuIndex = 0;
    g_game.state = STATE_PLAYING;
    SetStatus(COL_OK, "New match started!");
}

static void resetTimeCounter(void) {
    g_game.remainTime = (float)g_game.settings.TurnTimeOut;
}

static bool makeMove(int r, int c) {
    if (!valid(r, c) || g_game.board[r][c] != EMPTY) {
        PlayBeep(200, 70);
        SetStatus(COL_ERR, "Cell occupied or invalid!");
        return false;
    }
    place(r, c, g_game.currentTurn);
    PlayBeep(g_game.currentTurn == _X ? 700 : 900, 40);

    GameResult res = check_result(r, c, &g_game.winner);
    if (res == RESULT_WIN || res == RESULT_DRAW) {
        if (res == RESULT_DRAW) g_game.winner = EMPTY;
        g_game.isWinning = true;
        g_game.menuIndex = 0;
        g_game.state = STATE_GAMEOVER;
        if (res == RESULT_WIN) SetStatus(COL_OK, "Match finished!");
        else                   SetStatus(COL_DRAW, "Draw game!");
        return true;
    }
    g_game.currentTurn = (g_game.currentTurn == _X) ? _Y : _X;
    resetTimeCounter();
    SetStatus(COL_TEXT, "");
    return true;
}

static void makeAIMove(void) {
    if (g_game.state != STATE_PLAYING || g_game.isWinning) return;
    if (!g_game.isVsAI || g_game.currentTurn != g_game.aiSide) return;

    int botR = -1, botC = -1;
    bot_move(g_game.currentTurn, &botR, &botC);
    if (valid(botR, botC) && g_game.board[botR][botC] == EMPTY) makeMove(botR, botC);
}

static void doUndo(void) {
    if (!undo_move()) return;
    if (g_game.isVsAI) {
        if (move_count > 0) undo_move();
        g_game.currentTurn = _X;
    } else {
        g_game.currentTurn = (g_game.currentTurn == _X) ? _Y : _X;
    }
    resetTimeCounter();
    g_game.isWinning = false;
    SetStatus(COL_INFO, "Move undone.");
}

static void doHint(void) {
    int hintR = -1, hintC = -1;
    bot_move(g_game.currentTurn, &hintR, &hintC);
    if (valid(hintR, hintC)) {
        g_game.CursorY = hintR;
        g_game.CursorX = hintC;
        SetStatus(COL_OK, TextFormat("Hint: (%d, %d)", hintR + 1, hintC + 1));
    }
}

/* ---------- Hop thoai nhap ten tap tin ---------- */
static void OpenFilePrompt(bool saving) {
    isPromptingFile = true;
    isSavingFile = saving;
    fileInputLen = 0;
    fileInputBuf[0] = '\0';
    while (GetCharPressed() > 0) { }   /* bo ky tu cua phim tat L / T vua bam */
}
bool PromptSaveGame(void) { OpenFilePrompt(true);  return true; }
bool PromptLoadGame(void) { OpenFilePrompt(false); return true; }

static void CloseFilePrompt(void) {
    isPromptingFile = false;
    fileInputLen = 0;
    fileInputBuf[0] = '\0';
}

static void UpdateFilePrompt(void) {
    while (GetKeyPressed() > 0) { }
    int ch;
    while ((ch = GetCharPressed()) > 0) {
        if (ch >= 32 && ch <= 126 && fileInputLen < (int)sizeof(fileInputBuf) - 1) {
            fileInputBuf[fileInputLen++] = (char)ch;
            fileInputBuf[fileInputLen] = '\0';
        }
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && fileInputLen > 0)
        fileInputBuf[--fileInputLen] = '\0';

    if (IsKeyPressed(KEY_ESCAPE)) {
        CloseFilePrompt();
    } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (fileInputLen > 0) {
            if (isSavingFile) {
                if (SaveGame(fileInputBuf)) SetStatus(COL_OK, TextFormat("Saved: %s", fileInputBuf));
                else                        SetStatus(COL_ERR, "Failed to save file!");
            } else if (LoadGame(fileInputBuf)) {
                g_game.state = STATE_PLAYING;
                SetStatus(COL_OK, TextFormat("Loaded: %s", fileInputBuf));
            } else {
                SetStatus(COL_ERR, "File not found or corrupted!");
            }
        }
        CloseFilePrompt();
    }
}

/* ---------- Xu ly tung trang thai man hinh ---------- */
static void MainScreen(GameAction act) {
    Rectangle rects[MENU_ITEMS];
    for (int i = 0; i < MENU_ITEMS; i++) rects[i] = UIMenuItemRect(i);
    int clicked = HoverClick(rects, MENU_ITEMS);

    MoveMenu(act, MENU_ITEMS);
    if (act != ACT_SELECT && clicked == -1) return;

    int selected = (clicked != -1) ? clicked : g_game.menuIndex;
    switch (selected) {
    case 0: startNewMatch(true);  break;
    case 1: startNewMatch(false); break;
    case 2: OpenFilePrompt(false); break;
    case 3: g_game.state = STATE_SETTINGS; g_game.menuIndex = 0; break;
    case 4: g_game.state = STATE_TUTORIAL; break;
    case 5: g_game.state = STATE_ABOUT; break;
    case 6: g_game.state = STATE_QUIT; break;
    }
}

void Playing(GameAction act, float dt) {
    bool isHumanTurn = (!g_game.isVsAI) || (g_game.currentTurn == _X);

    if (g_game.settings.TurnTimeOut > 0 && isHumanTurn) {
        g_game.remainTime -= dt;
        if (g_game.remainTime <= 0.0f) {
            g_game.remainTime = 0.0f;
            g_game.isWinning = true;
            g_game.winner = (g_game.currentTurn == _X) ? _Y : _X;
            g_game.menuIndex = 0;
            g_game.state = STATE_GAMEOVER;
            return;
        }
    }

    if (act == ACT_UP    && g_game.CursorY > 0)              g_game.CursorY--;
    if (act == ACT_DOWN  && g_game.CursorY < BOARD_SIZE - 1) g_game.CursorY++;
    if (act == ACT_LEFT  && g_game.CursorX > 0)              g_game.CursorX--;
    if (act == ACT_RIGHT && g_game.CursorX < BOARD_SIZE - 1) g_game.CursorX++;

    if (act == ACT_BACK)         { g_game.menuIndex = 0; g_game.state = STATE_PAUSE; return; }
    if (act == ACT_SAVE)         { OpenFilePrompt(true);  return; }
    if (act == ACT_LOAD)         { OpenFilePrompt(false); return; }
    if (act == ACT_RESTART)      { startNewMatch(g_game.isVsAI); return; }
    if (act == ACT_UNDO)         doUndo();
    if (act == ACT_HINT)         doHint();

    if (isHumanTurn) {
        if (act == ACT_SELECT) {
            makeMove(g_game.CursorY, g_game.CursorX);
        } else if (mouseClick) {
            int c = (int)((mousePos.x - BOARD_OX) / BOARD_CELL);
            int r = (int)((mousePos.y - BOARD_OY) / BOARD_CELL);
            if (mousePos.x >= BOARD_OX && mousePos.y >= BOARD_OY && valid(r, c)) {
                g_game.CursorX = c;
                g_game.CursorY = r;
                makeMove(r, c);
            } else {
                for (int b = 0; b < 5; b++) {
                    if (!CheckCollisionPointRec(mousePos, panelBtns[b].rect)) continue;
                    if (b == 0)      doUndo();
                    else if (b == 1) doHint();
                    else if (b == 2) OpenFilePrompt(true);
                    else if (b == 3) OpenFilePrompt(false);
                    else             startNewMatch(g_game.isVsAI);
                    break;
                }
            }
        }
    }
    makeAIMove();      /* may danh khi toi luot (ke ca sau khi tai game) */
}

static void PlayMode(GameAction act) {
    Rectangle card = { SCREEN_W / 2.0f - 210.0f, 155.0f, 420.0f, 210.0f };
    Rectangle rects[2];
    for (int i = 0; i < 2; i++)
        rects[i] = (Rectangle){ card.x + 40.0f, card.y + 34.0f + i * 76.0f, card.width - 80.0f, 54.0f };
    int clicked = HoverClick(rects, 2);

    MoveMenu(act, 2);
    if (act == ACT_BACK) GoMenu(0);
    else if (act == ACT_SELECT || clicked != -1)
        startNewMatch(((clicked != -1) ? clicked : g_game.menuIndex) == 1);
}

static void SettingsMenu(GameAction act) {
    Rectangle card = { SCREEN_W / 2.0f - 245.0f, 116.0f, 490.0f, 426.0f };
    Rectangle rects[6];
    for (int i = 0; i < 6; i++)
        rects[i] = (Rectangle){ card.x + 32.0f, card.y + 22.0f + i * 64.0f, card.width - 64.0f, 48.0f };
    int clicked = HoverClick(rects, 6);

    MoveMenu(act, 6);
    if (act == ACT_BACK) { GoMenu(3); return; }

    int dir = 0;
    if (act == ACT_LEFT) dir = -1;
    if (act == ACT_RIGHT || act == ACT_SELECT || clicked != -1) dir = 1;
    if (dir == 0) return;

    Settings* s = &g_game.settings;
    switch (g_game.menuIndex) {
    case 0: s->SoundEnabled = !s->SoundEnabled; break;
    case 1: s->P1_control = (s->P1_control == KEYSET_WASD) ? KEYSET_ARROWS : KEYSET_WASD; break;
    case 2: s->P2_control = (s->P2_control == KEYSET_ARROWS) ? KEYSET_WASD : KEYSET_ARROWS; break;
    case 3: {
        int opts[4] = { 15, 30, 60, 0 }, cur = 0;
        for (int i = 0; i < 4; i++) if (s->TurnTimeOut == opts[i]) { cur = i; break; }
        s->TurnTimeOut = opts[(cur + dir + 4) % 4];
        break;
    }
    case 4: s->color_P1 = (s->color_P1 + dir + 4) % 4; break;
    case 5: s->color_P2 = (s->color_P2 + dir + 4) % 4; break;
    }
}

static void InfoScreen(GameAction act, int returnMenuIndex) {
    if (act == ACT_BACK || act == ACT_SELECT || mouseClick) GoMenu(returnMenuIndex);
}

static void PauseGame(GameAction act) {
    Rectangle box = { SCREEN_W / 2.0f - 180.0f, 180.0f, 360.0f, 310.0f };
    Rectangle rects[3];
    for (int i = 0; i < 3; i++)
        rects[i] = (Rectangle){ box.x + 50.0f, box.y + 80.0f + i * 68.0f, 260.0f, 48.0f };
    int clicked = HoverClick(rects, 3);

    MoveMenu(act, 3);
    if (act == ACT_BACK) { g_game.state = STATE_PLAYING; return; }
    if (act == ACT_SELECT || clicked != -1) {
        int sel = (clicked != -1) ? clicked : g_game.menuIndex;
        if (sel == 0)      g_game.state = STATE_PLAYING;
        else if (sel == 1) startNewMatch(g_game.isVsAI);
        else               GoMenu(0);
    }
}

static void GameOver(GameAction act) {
    Rectangle banner = { BOARD_OX + 40.0f, BOARD_OY + 210.0f, (float)(BOARD_SIZE * BOARD_CELL - 80), 170.0f };
    Rectangle rects[2] = {
        { banner.x + 55.0f, banner.y + 86.0f, 210.0f, 48.0f },
        { banner.x + banner.width - 265.0f, banner.y + 86.0f, 210.0f, 48.0f } };
    int clicked = HoverClick(rects, 2);

    if (act == ACT_UP || act == ACT_DOWN || act == ACT_LEFT || act == ACT_RIGHT)
        g_game.menuIndex = (g_game.menuIndex + 1) % 2;
    if (act == ACT_SELECT || clicked != -1) {
        int sel = (clicked != -1) ? clicked : g_game.menuIndex;
        if (sel == 0) startNewMatch(g_game.isVsAI);
        else          GoMenu(0);
    }
}

/* ---------- Vong lap su kien ---------- */
void dispatchGameFlow(float dt) {
    mousePos = GetMousePosition();
    mouseClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if (isPromptingFile) {          /* dang go ten file: khong nhan phim tat */
        UpdateFilePrompt();
        return;
    }

    RawKey key = pollRawKey();
    GameAction action = mapkeytoAction(key);

    if (action == ACT_MUTE) {
        g_game.settings.SoundEnabled = !g_game.settings.SoundEnabled;
        action = ACT_NONE;
    }

    switch (g_game.state) {
    case STATE_MENU:      MainScreen(action); break;
    case STATE_PLAY_MODE: PlayMode(action); break;
    case STATE_SETTINGS:  SettingsMenu(action); break;
    case STATE_ABOUT:     InfoScreen(action, 5); break;
    case STATE_TUTORIAL:  InfoScreen(action, 4); break;
    case STATE_PLAYING:   Playing(action, dt); break;
    case STATE_PAUSE:     PauseGame(action); break;
    case STATE_GAMEOVER:  GameOver(action); break;
    default: break;
    }
}

void InitEvent(void) {
    float x1 = PANEL_X + 18.0f, x2 = PANEL_X + 192.0f, y = PANEL_Y + 286.0f;
    panelBtns[0] = (UIButton){ { x1, y,         160.0f, 38.0f }, "Undo (Z)",    false, false };
    panelBtns[1] = (UIButton){ { x2, y,         160.0f, 38.0f }, "Hint (H)",    false, false };
    panelBtns[2] = (UIButton){ { x1, y + 48.0f, 160.0f, 38.0f }, "Save (L)",    false, false };
    panelBtns[3] = (UIButton){ { x2, y + 48.0f, 160.0f, 38.0f }, "Load (T)",    false, false };
    panelBtns[4] = (UIButton){ { x1, y + 96.0f, 334.0f, 38.0f }, "Restart (R)", false, false };
    statusMsg[0] = '\0';
    fileInputBuf[0] = '\0';
}

void DrawEvent(void) {
    BeginDrawing();
    DrawCaroScreen(GetMousePosition(), IsMouseButtonPressed(MOUSE_BUTTON_LEFT),
        isPromptingFile, isSavingFile, fileInputBuf, statusMsg, statusColor, panelBtns);
    EndDrawing();
}
