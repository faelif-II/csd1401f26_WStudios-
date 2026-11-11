#pragma once

#define HISTORY_MAXSIZE 7
#define HISTORY_MAXMESSAGE_LENGTH 64
#define BG_HISTORY_WIDTH 500.0f
#define BG_HISTORY_HEIGHT 474.0f
#define BG_HISTORY_HEIGHT_2 145.0f


void LogHistoryMessage(const char* message);
void DrawHistoryMessageBoard();

void InitHistoryBackground();
void UnloadHistoryBackground();