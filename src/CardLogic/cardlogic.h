#pragma once
#include "../ChessEngine/chessengine.h"

#define deck_size 13 // total deck size, number of cards present
#define initial_handsize 3 // starting hand size
#define max_handsize 5 // maximum hand size
#define cardwidth 200.0f // standard card size is 635 x 889
#define cardheight 280.0f // 200 x 280 is equivilant ratio

extern CP_Image back;
extern int animation_finish;

enum abilityID // assign each card a unique enum to label their ability name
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
void card_logic_update(Board_Settings boardSettings);
void card_logic_update_player2(Board_Settings boardSettings);
//Save one ability card reward for a Blackjack win
//Own turn wins animate , off turn wins go straight into the winning player's hand when there is space
//id 1 is the primary right hand , id 0 is the secondary left hand
//A full hand keeps the reward waiting , off turn rewards still skip animation when a slot opens later
void card_logic_award_blackjack_win(int id);
//void card_logic_update_player2(Board_Settings boardSettings);
void card_logic_exit(void);

void DrawWithoutAnimation(int player, int upperlimit, int lowerlimit);

void Player_Primary_Hand(int lowerLimit, int upperLimit);
void Player_Secondary_Hand(int weightLimit, int upperLimit);

int bot_get_handsize(void);
int bot_get_card_ability(int index);
void bot_use_card(int index, int boardPos);