#pragma once
#include "../ChessEngine/chessengine.h"

void card_logic_init(void);
void card_logic_update(Board_Settings boardSettings);
//Save one ability card reward for a Blackjack win
//card_logic_update draws it when the hand has space
void card_logic_award_blackjack_win(void);
//void card_logic_update_player2(Board_Settings boardSettings);
void card_logic_exit(void);
