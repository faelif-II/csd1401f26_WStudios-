//---------------------------------------------------------
// file:     cardlogic.h
// author:   Tze Han
// email:    tzehan.lim@digipen.edu		       
//
// brief:    Main declaration for functions and variables
//           used in Card Logic.
//			 Card Logic handles all logic related to
//			 the different ability cards and also the
//			 different users hand.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once
#include "../ChessEngine/chessengine.h"
#include <stdbool.h>

#define deck_size 13 // total deck size, number of cards present
#define initial_handsize 3 // starting hand size
#define max_handsize 5 // maximum hand size
#define cardwidth (635.0f * 0.25f)// standard card size is 635 x 889
#define cardheight (889.0f * 0.25f) // 127.0 x 177.8 is equivilant ratio

extern CP_Image back;
extern bool zoom_primary_on;

enum abilityID : unsigned int // assign each card a unique enum to label their ability name
{
	ability_summonrook,
	ability_summonbishop,
	ability_summonpawn,
	ability_summonknight,
	ability_summonqueen,
	ability_fireball,
	ability_swap,
	ability_extraturn,
	ability_promotepawn,
	ability_promoterook,
	ability_promotebishop,
	ability_promoteknight,
	ability_promotequeen
};

typedef struct // create type named "card"
{
	CP_Image image;
	const char* name;
	int numID;
	abilityID ability;
} Card;

void Card_Weight(int lowerLimit, int upperLimit);
void Layout(float x[], int count, float centerx);
void card_logic_init(void);
void card_logic_update(Board_Settings boardSettings, int singlePlayer);
void card_logic_update_secondary(Board_Settings boardSettings, int automaticRewards);
//void card_logic_update_player2(Board_Settings boardSettings);
//void card_logic_update_bot(Board_Settings boardSettings);
//Queue an ability card for a Blackjack win , 1 for right player and 0 for left
//Wait for that player's turn and space in their hand before animating the card
void card_logic_award_blackjack_win(int id);
bool card_logic_secondary_blackjack_draw_active(void);
PIECE_TYPE GetPieceByAbilityID(abilityID id, PIECE_TYPE ptype = EMPTY);
//void card_logic_update_player2(Board_Settings boardSettings);
void card_logic_exit(void);

void DrawWithoutAnimation(int player, int upperlimit = 0, int lowerlimit = deck_size - 1);
void ClearAllDecks(void);

void Player_Primary_Hand(int lowerLimit, int upperLimit);
void Player_Secondary_Hand(int weightLimit, int upperLimit);

int bot_get_handsize(void);
int bot_get_card_ability(int index);
void bot_use_card(int index, int boardPos);