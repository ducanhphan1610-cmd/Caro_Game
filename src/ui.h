#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "caro.h"

#define SCREEN_W 1120
#define SCREEN_H 720

#define BOARD_CELL 40
#define BOARD_OX   50
#define BOARD_OY   65

#define PANEL_X    (BOARD_OX + BOARD_SIZE * BOARD_CELL + 35)
#define PANEL_Y    BOARD_OY
#define PANEL_W    370
#define PANEL_H    (BOARD_SIZE * BOARD_CELL)

#define MENU_ITEMS 7   /* 1 Player, 2 Players, Load, Settings, Tutorial, About, Exit */

typedef struct {
    Rectangle rect;
    const char* label;
    bool hovered;
    bool active;
} UIButton;

void InitRaylibUI(void);
void CloseRaylibUI(void);

void PlayBeep(int freq, int ms);
Rectangle UIMenuItemRect(int i);   /* vung bam cua nut thu i trong menu chinh */
void DrawCaroScreen(Vector2 mousePos, bool mousePressed,
    bool isPromptingFile, bool isSavingFile,
    const char* fileInputBuf, const char* statusMsg,
    Color statusColor, UIButton panelBtns[5]);

#endif
