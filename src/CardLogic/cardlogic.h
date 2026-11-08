#pragma once
#include "../ChessEngine/chessengine.h"

#define deck_size 13 // total deck size, number of cards present

void card_logic_init(void);
void card_logic_update(Board_Settings boardSettings);
void card_logic_update_player2(Board_Settings boardSettings);
//Save one ability card reward for a Blackjack win
//card_logic_update draws it when the hand has space
void card_logic_award_blackjack_win(int id);
//void card_logic_update_player2(Board_Settings boardSettings);
void card_logic_exit(void);

void Player_Primary_Hand(int lowerLimit, int upperLimit);
void Player_Secondary_Hand(int weightLimit, int upperLimit);

int bot_get_handsize(void);
int bot_get_card_ability(int index);
void bot_use_card(int index, int boardPos);