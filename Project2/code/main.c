
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "caro.h"
#include "board.h"
#include "event.h"
#include "ui.h"

Game g_game;

/* ---------- Luu / tai van co ---------- */
int SaveGame(const char* filename) {
    FILE* f = fopen(filename, "w");
    if (f == NULL) return 0;
    fprintf(f, "%s\n", g_game.gamename);
    fprintf(f, "%d %d %d %.2f\n", g_game.currentTurn, g_game.isVsAI ? 1 : 0, move_count, g_game.remainTime);
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) fprintf(f, "%d ", g_game.board[i][j]);
        fprintf(f, "\n");
    }
    for (int k = 0; k < move_count; k++) fprintf(f, "%d %d\n", hist_r[k], hist_c[k]);
    return fclose(f) == 0;
}

/* Doc va kiem tra het truoc, chi ghi de van hien tai khi tap tin hop le */
int LoadGame(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) return 0;

    char name[32];
    int turn = 0, vsAI = 0, moves = 0;
    float remTime = 0.0f;
    int cells[BOARD_SIZE][BOARD_SIZE];
    int hr[BOARD_SIZE * BOARD_SIZE], hc[BOARD_SIZE * BOARD_SIZE];

    bool ok = fscanf(f, " %31[^\n]", name) == 1
        && fscanf(f, "%d %d %d %f", &turn, &vsAI, &moves, &remTime) == 4
        && (turn == _X || turn == _Y)
        && moves >= 0 && moves <= BOARD_SIZE * BOARD_SIZE;
    for (int i = 0; ok && i < BOARD_SIZE; i++)
        for (int j = 0; ok && j < BOARD_SIZE; j++)
            ok = fscanf(f, "%d", &cells[i][j]) == 1 && cells[i][j] >= 0 && cells[i][j] <= 2;
    for (int k = 0; ok && k < moves; k++)
        ok = fscanf(f, "%d %d", &hr[k], &hc[k]) == 2 && valid(hr[k], hc[k]);
    fclose(f);
    if (!ok) return 0;

    board_reset();
    snprintf(g_game.gamename, sizeof(g_game.gamename), "%s", name);
    g_game.currentTurn = (CellState)turn;
    g_game.isVsAI = (vsAI == 1);
    g_game.aiSide = _Y;
    g_game.remainTime = remTime;
    g_game.winner = EMPTY;
    g_game.isWinning = false;
    g_game.CursorX = BOARD_SIZE / 2;
    g_game.CursorY = BOARD_SIZE / 2;
    for (int i = 0; i < BOARD_SIZE; i++)
        for (int j = 0; j < BOARD_SIZE; j++) g_game.board[i][j] = (CellState)cells[i][j];
    move_count = moves;
    memcpy(hist_r, hr, moves * sizeof(int));
    memcpy(hist_c, hc, moves * sizeof(int));
    return 1;
}

int main(void) {
    srand((unsigned int)time(NULL));
    InitRaylibUI();

    strcpy(g_game.gamename, "CARO 15x15");
    g_game.settings.SoundEnabled = true;
    g_game.settings.TurnTimeOut = 30;
    g_game.settings.P1_control = KEYSET_WASD;
    g_game.settings.P2_control = KEYSET_ARROWS;
    g_game.settings.color_P1 = 0;
    g_game.settings.color_P2 = 1;
    g_game.state = STATE_MENU;
    g_game.menuIndex = 0;
    InitEvent();

    while (!WindowShouldClose() && g_game.state != STATE_QUIT) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;
        dispatchGameFlow(dt);
        DrawEvent();
    }

    CloseRaylibUI();
    return 0;
}
