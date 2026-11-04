#pragma once

#define HISTORY_MAXSIZE 10
#define HISTORY_MAXMESSAGE_LENGTH 58

void LogHistoryMessage(const char* message);
void DrawHistoryMessageBoard();