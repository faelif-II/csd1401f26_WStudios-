//---------------------------------------------------------
// file:	cardlogic.cpp
// author:	Tze Han
// email:	tzehan.lim@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in Card Logic.
//             Card Logic handles all logic related to
//             the different ability cards and also the
//             different users hand.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#include "cprocessing.h"
#include "cardlogic.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../Animation/animation.h"
#include "../Blackjack/blackjackengine.h"
#include "../History/history.h"
#include "../VFX/vfx.h"
#include "../SFX/sfx.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
// #include <list>

CP_Vector primaryuser; // define the area of where the player 1 will hold their cards
CP_Vector secondaryuser; // define the area of where player 2 will hold their cards
CP_Image back = NULL;
CP_Vector primarydiscard;
CP_Vector secondarydiscard;

float hand_width = 940.0f; // users hand width and height
float hand_height = 252.0f;

float width, height; // window width and height
float hand_movement = 500.0f; // card hover speed
float card_gap = -80.0f; // dist between each card in the hand

unsigned int drawn = 0; // drawn card from deck
unsigned int weight = 0; // weight for card rarity
float discard_x = 200.0f;
float discard_y = 200.0f;

// primary player hand
float card_ymovement[max_handsize]; // individual card movement based on hover
int current_handsize = 0; // adjustable handsize
int held = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card
static float x[max_handsize] = { 0 }; // store each cards x position
bool zoom_primary_on = false; // check to enlarge and view primary player card in pvp mode
static CP_Image zoom_primary_image; // drawing of the enlarged card in pvp mode

// secondary player hand
float card_ymovement_secondary[max_handsize]; // individual card movement based on hover
int current_handsize_secondary = 0; // adjustable handsize
int held_secondary = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered_secondary = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card
static float x_secondary[max_handsize] = { 0 }; // store each cards x position
static int isExtraTurnActive = 0;


//All wins wait here until the receiving hand's own-turn update can start their animation
//These numbers count rewards waiting to be delivered , they do not count the cards already in a hand
//Primary is the right hand with reward ID 1 , secondary is the left hand with reward ID 0
int pending_blackjack_draws = 0;
int pending_blackjack_draws_secondary = 0;

Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)
// each deck[i] will contain exactly 1 image and a corresponding name

Card primaryhand[max_handsize]; // player 1 hand
Card secondaryhand[max_handsize]; // for player 2

const char* bgCardBorderPath = "Assets/Background/Background_Card_Border.png";
const char* bgDiscardIconPath = "Assets/Background/Background_Trash_Icon.png";
const char* bgExtraDrawPath = "Assets/Background/Background_Extra_Counter.png";
CP_Image bgCardBorder;
CP_Image bgDiscardIcon;
CP_Image bgExtraDraw;

//Cards have to be ordered from lowest rarity to highest rarity
static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"Assets/Cards/Summon_Card_Rook.png",
	"Assets/Cards/Summon_Card_Bishop.png",
	"Assets/Cards/Summon_Card_Pawn.png",
	"Assets/Cards/Summon_Card_Knight.png",
	"Assets/Cards/Summon_Card_Queen.png",
	"Assets/Cards/Ability_Card_Fireball.png",
	"Assets/Cards/Ability_Card_Swap.png",
	"Assets/Cards/Ability_Card_ExtraTurn.png",
	"Assets/Cards/Ability_Card_ChangePawn.png",
	"Assets/Cards/Ability_Card_ChangeRook.png",
	"Assets/Cards/Ability_Card_ChangeBishop.png",
	"Assets/Cards/Ability_Card_ChangeKnight.png",
	"Assets/Cards/Ability_Card_ChangeQueen.png"
};
static const char* card_names[deck_size] = {
	"SUMMON ROOK",
	"SUMMON BISHOP",
	"SUMMON PAWN",
	"SUMMON KNIGHT",
	"SUMMON QUEEN",
	"FIREBALL",
	"SWAP",
	"EXTRA TURN",
	"CHANGE PAWN",
	"CHANGE ROOK",
	"CHANGE BISHOP",
	"CHANGE KNIGHT",
	"CHANGE QUEEN"
}; // list of card names to be given
static const abilityID card_ability[deck_size] = {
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


PIECE_TYPE GetPieceByAbilityID(abilityID id, PIECE_TYPE ptype)
{

	switch (id) {
	case ability_summonrook:
		return (gameTurnState == TURN_PLAYER) ? B_ROOK : W_ROOK;
	case ability_promoterook:
		return (ptype >= W_PAWN && ptype <= W_KING) ? W_ROOK :
			(ptype >= B_PAWN && ptype <= B_KING) ? B_ROOK : EMPTY;
	case ability_summonbishop:
		return (gameTurnState == TURN_PLAYER) ? B_BISHOP : W_BISHOP;
	case ability_promotebishop:
		return (ptype >= W_PAWN && ptype <= W_KING) ? W_BISHOP :
			(ptype >= B_PAWN && ptype <= B_KING) ? B_BISHOP : EMPTY;
	case ability_summonknight:
		return (gameTurnState == TURN_PLAYER) ? B_KNIGHT : W_KNIGHT;
	case ability_promoteknight:
		return (ptype >= W_PAWN && ptype <= W_KING) ? W_KNIGHT :
			(ptype >= B_PAWN && ptype <= B_KING) ? B_KNIGHT : EMPTY;
	case ability_summonqueen:
		return (gameTurnState == TURN_PLAYER) ? B_QUEEN : W_QUEEN;
	case ability_promotequeen:
		return (ptype >= W_PAWN && ptype <= W_KING) ? W_QUEEN :
			(ptype >= B_PAWN && ptype <= B_KING) ? B_QUEEN : EMPTY;
	case ability_summonpawn:
		return (gameTurnState == TURN_PLAYER) ? B_FIRSTPAWN : W_FIRSTPAWN;
	case ability_promotepawn:
		return (ptype >= W_PAWN && ptype <= W_KING) ? W_FIRSTPAWN :
			(ptype >= B_PAWN && ptype <= B_KING) ? B_FIRSTPAWN : EMPTY;
	default:
		return EMPTY;
	}
}

// list of abilities that cards will do
void ability_use(abilityID id, int boardPos)
{
	const PIECE_TYPE targetPiece = GetPieceTypeFromBoardPosition(boardPos);

	if ((id >= ability_promotepawn && id <= ability_promotequeen) && (targetPiece == EMPTY || targetPiece % 10 == W_KING % 10))
	{
		return;
	}

	if (gameTurnState == TURN_PLAYER)
	{
		for (int i = held; i < max_handsize - 1; i++) {
			primaryhand[i] = primaryhand[i + 1];
		}
		current_handsize--;
	}
	else
	{
		for (int i = held_secondary; i < max_handsize - 1; i++) {
			secondaryhand[i] = secondaryhand[i + 1];
		}
		current_handsize_secondary--;
	}

	std::list<int> boardPosList = GetNeighbourTiles(boardPos, 1);

	switch (id) {
	case ability_summonrook:
	case ability_promoterook:
	case ability_summonbishop:
	case ability_promotebishop:
	case ability_summonknight:
	case ability_promoteknight:
	case ability_summonqueen:
	case ability_summonpawn:
	case ability_promotepawn:
	{
		if (id >= ability_promotepawn && id <= ability_promotequeen) Play_SFX(CARDSFX_CHANGE);

		const PIECE_TYPE replacement = GetPieceByAbilityID(id, targetPiece);
		if (replacement != EMPTY)
		{
			AddPieceToBoard(replacement, boardPos);
		}
		break;
	}
	case ability_promotequeen:
	{
		if (id >= ability_promotepawn && id <= ability_promotequeen) Play_SFX(CARDSFX_CHANGE);

		const PIECE_TYPE replacement = GetPieceByAbilityID(id, targetPiece);
		if (replacement != EMPTY)
		{
			AddPieceToBoard(replacement, boardPos, B_ROOK);
		}
		break;
	}
	case ability_fireball:
	{
		isShaking = 1;
		CP_Vector explPos = BoardPositionToScreenCoordinates(activeBoard, boardPos);
		toGenerateExplosionAmount++;
		Generate_Explosion(explPos.x + activeBoard.squareSize / 2, explPos.y + activeBoard.squareSize / 2, 100.0f, 0.5f, CP_Color_Create(255, 127, 39, 255), 1);
		Play_SFX(CARDSFX_FIREBALL);
		for (int boardPos : boardPosList)
		{
			RemovePieceFromBoard(boardPos);
		}
		break;
	}
	case ability_swap:
		StartSwap(boardPos);
		break;
	case ability_extraturn:
		gameTurnState == TURN_PLAYER ? blackMoves++ : whiteMoves++;
		Play_SFX(CARDSFX_EXTRATURN);
		break;
	// add more ability types
	//default:
		//printf("error");
	}

	// Write to message board
	if (id != ability_swap)
	{
		char buffer[HISTORY_MAXMESSAGE_LENGTH];
		sprintf_s(buffer, 40, "[%s] used [%s] at [%c%d]",
			gameTurnState == TURN_PLAYER ? "BLACK" : "WHITE", card_names[(int)id]
			, 'a' + boardPos / 10 - 1, boardPos % 10);
		LogHistoryMessage(buffer);
	}

}

// free to assign card weights
void Card_Weight(int lowerLimit = 0, int upperLimit = deck_size - 1)
{
	drawn = CP_Random_RangeInt(lowerLimit, upperLimit); //
}

//Queue the ability card animation , return true if it was added
//Only read handsize here so a normal int is enough
static bool Draw_To_Hand(int handsize, float center_x, float rest_y, bool automatic = false, int owner = 0)
{
	int waiting = Cards_In_Queue(owner); // number of cards in draw queue
	if (handsize + waiting >= max_handsize || isSwapping)
	{
		return false; //Hand is full so keep the reward waiting
	}

	Card_Weight(); //Pick an ability card from the ability deck
	float next_x[max_handsize] = {};
	Layout(next_x, handsize + waiting + 1, center_x);
	float target_x = next_x[handsize + waiting]; //Put the new card after cards already held or waiting
	return Start_Draw(handsize, target_x, rest_y, deck[drawn], automatic, owner);
}


// first initialisation when new game starts
// drawing of a single card into user hand
void DrawWithoutAnimation(int player, int upperlimit, int lowerlimit)
{
	Card_Weight(upperlimit, lowerlimit);
	player ? primaryhand[current_handsize] = deck[drawn] : secondaryhand[current_handsize_secondary] = deck[drawn];
	player ? current_handsize++ : current_handsize_secondary++;
}

//Add 1 waiting ability card , each player gets it on their own turn
//ID 1 is Black on the right , ID 0 is White on the left
void card_logic_award_blackjack_win(int id)
{
    if (id == 1)
    {
        pending_blackjack_draws++;
    }
    else
    {
        pending_blackjack_draws_secondary++;
    }
}

bool card_logic_secondary_blackjack_draw_active(void)
{
    return pending_blackjack_draws_secondary > 0 || Cards_In_Queue() > 0;
}

// measurements to draw cards onto hand
void Layout(float x[], int count, float centerx)
{
	float row_width = (count * cardwidth) + ((count - 1) * card_gap); // calculate how wide row is based on number of cards in hand
	float first_card = (centerx - (row_width / 2.0f)) + (cardwidth / 2.0f); // calculate where first card will be placed

	for (int i = 0; i < count; i++) { // calculate where each card is supposed to be in initial draw
		x[i] = first_card + (i * (cardwidth + card_gap)); // x axis placement for each card
	}
}

// checks whether mouse cursor is hovering over a certain card
void Hand_Update_Hover(float x[], float mouse_x, float mouse_y)
{
	if (hovered >= current_handsize ||
		(hovered != -1 && !hand_hover(x[hovered], card_ymovement[hovered], cardwidth, cardheight, mouse_x, mouse_y))) {
		hovered = -1;
	}
	if (hovered == -1) {
		for (int i = current_handsize - 1; i >= 0; i--) {
			if (hand_hover(x[i], card_ymovement[i], cardwidth, cardheight, mouse_x, mouse_y)) {
				hovered = i;
				break;
			}
		}
	}
	if (held != -1) {
		hovered = -1;
	}
}

// animates the hovered over card to rise up
void Hand_Animate(float dt)
{
	float rest_y = height;
	float top_y = height - cardheight / 2.0f;
	float step = hand_movement * dt;

	for (int i = 0; i < current_handsize; i++) {
		if (i == hovered) {
			card_ymovement[i] -= step;
			if (card_ymovement[i] < top_y) card_ymovement[i] = top_y;
		}
		else {
			card_ymovement[i] += step;
			if (card_ymovement[i] > rest_y) card_ymovement[i] = rest_y;
		}
	}
}

// grabbing a card using the mouse
void Mouse_Grab(void)
{
	// pick up the card that mouse clicked on
	if (hovered != -1 && held == -1 && CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		held = hovered;
	}

	// drop the card when mouse released
	if (CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) {
		held = -1;
	}
}

// checks whether mouse cursor is hovering over a certain card
void Hand_Update_Hover_Secondary(float x_secondary[], float mouse_x, float mouse_y)
{
	if (hovered_secondary >= current_handsize_secondary ||
		(hovered_secondary != -1 && !hand_hover(x_secondary[hovered_secondary], card_ymovement[hovered_secondary], cardwidth, cardheight, mouse_x, mouse_y))) {
		hovered_secondary = -1;
	}
	if (hovered_secondary == -1) {
		for (int i = current_handsize_secondary - 1; i >= 0; i--) {
			if (hand_hover(x_secondary[i], card_ymovement[i], cardwidth, cardheight, mouse_x, mouse_y)) {
				hovered_secondary = i;
				break;
			}
		}
	}
	if (held_secondary != -1) {
		hovered_secondary = -1;
	}
}

// animates the hovered over card to rise up
void Hand_Animate_Secondary(float dt)
{
	float rest_y_sec = height;
	float top_y_sec = height - cardheight / 2.0f;
	float step_sec = hand_movement * dt;

	for (int i = 0; i < current_handsize_secondary; i++) {
		if (i == hovered_secondary) {
			card_ymovement_secondary[i] -= step_sec;
			if (card_ymovement_secondary[i] < top_y_sec) card_ymovement_secondary[i] = top_y_sec;
		}
		else {
			card_ymovement_secondary[i] += step_sec;
			if (card_ymovement_secondary[i] > rest_y_sec) card_ymovement_secondary[i] = rest_y_sec;
		}
	}
}

// grabbing a card using the mouse
void Mouse_Grab_Secondary(void)
{
	// pick up the card that mouse clicked on
	if (hovered_secondary != -1 && held_secondary == -1 && CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		held_secondary = hovered_secondary;
	}

	// drop the card when mouse released
	if (CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) {
		held_secondary = -1;
	}
}


void Remove_Card(Card hand[], int* handsize, int index)
{
	for (int i = index; i < *handsize - 1; i++) {
		hand[i] = hand[i + 1];
	}
	(*handsize)--;
}

void ClearAllDecks()
{
	while (current_handsize)
	{
		Remove_Card(primaryhand, &current_handsize, current_handsize - 1);
	}
	while (current_handsize_secondary)
	{
		Remove_Card(secondaryhand, &current_handsize_secondary, current_handsize_secondary - 1);
	}
}


void card_logic_init(void)
{
	//Both players start a new chess game with empty ability hands
	current_handsize = 0;
	current_handsize_secondary = 0;
	//Clear waiting Blackjack rewards for the new chess game
	pending_blackjack_draws = 0;
	pending_blackjack_draws_secondary = 0;

	Reset_Draw(); //Clear card animations from the previous game
	//-1 means neither player is holding or hovering over a card yet
	held = -1;
	hovered = -1;
	held_secondary = -1;
	hovered_secondary = -1;
	// necessary stuff
	width = (float)CP_System_GetWindowWidth();
	height = (float)CP_System_GetWindowHeight();
	CP_Settings_RectMode(CP_POSITION_CENTER);

	// everything else
	back = CP_Image_Load("Assets/Cards/Card_Back.png");
	primaryuser = CP_Vector_Set(width * 0.82f, height);
	secondaryuser = CP_Vector_Set(width * 0.18f, height);
	primarydiscard = CP_Vector_Set(width * 0.925f, height * 0.72f);
	secondarydiscard = CP_Vector_Set(width * 0.075f, height * 0.72f);
	
	// loading up all images and naming each of them
	for (int i = 0; i < deck_size; i++) {
		deck[i].image = CP_Image_Load(card_files[i]); // assign a image to the selected deck slot, starts from deck 0 to wtv
		deck[i].name = card_names[i]; // assign a name to the selected deck slot
		deck[i].numID = i;
		deck[i].ability = card_ability[i]; // assign a ability name to the selected deck slot
		if (deck[i].image == NULL) { // troubleshoot if image does not load
			//printf("failed to load %s\n", card_files[i]);
		}
	}

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for primary hand
		card_ymovement[i] = height;
	}

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for secondary hand
		card_ymovement_secondary[i] = height;
	}

	DrawWithoutAnimation(0,0,4);
	DrawWithoutAnimation(1,0,4);
	for (int i = 0; i < 2; i++)
	{
		DrawWithoutAnimation(0);
		DrawWithoutAnimation(1);
	}

	bgCardBorder = CP_Image_Load(bgCardBorderPath);
	bgDiscardIcon = CP_Image_Load(bgDiscardIconPath);
	bgExtraDraw = CP_Image_Load(bgExtraDrawPath);
}

// player 1
void card_logic_update(Board_Settings boardSettings, int singlePlayer)
{
	if (singlePlayer && primaryuser.x != width * 0.775f)
	{
		primaryuser = CP_Vector_Set(width * 0.775f, height);
	}
	// DISCARD PILE ===========================================================================================================
	CP_Settings_Fill(CP_Color_Create(162, 55, 62, 150));
	CP_Settings_NoStroke();
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(primarydiscard.x, primarydiscard.y, discard_x, discard_y); // temporary square to show discard area
	CP_Image_Draw(bgDiscardIcon, primarydiscard.x, primarydiscard.y, CP_Image_GetWidth(bgDiscardIcon) * 0.8f, CP_Image_GetHeight(bgDiscardIcon) * 0.8f, 255);
	zoom_primary_on = false;
	CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255));


	//This runs before the early return below so an off turn player can still receive a Blackjack reward
	//Call it once here for both hands , card_logic_update_player2 does not need to call it again
	//updateBlackjackRewards(); //Deliver rewards for either player on every turn
	//float x[max_handsize] = { 0 }; // store each cards x position

	
	if (gameTurnState == TURN_PLAYER)
	{
		Generate_Bubbles(primaryuser.x, primaryuser.y - cardheight / 2, 50.0f,
			cardwidth * 3, 5.0f, 10, 40.0f, 5.0f, CP_Color_Create(255, 127, 39, 255));
		
	}
	
	CP_Image_Draw(bgCardBorder, primaryuser.x, primaryuser.y - cardheight / 2 + BG_PADDING, singlePlayer ? cardwidth * 4 : cardwidth * 4 - BG_PADDING, cardheight, 255);
	//CP_Image_Draw_ScaledBy9Slice(bgCardBorder, primaryuser.x, primaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 4, cardheight, 255);

	if (gameTurnState == TURN_PLAYER)
	{
		Draw_Glow(primaryuser.x, primaryuser.y - cardheight / 2 + BG_PADDING,
			cardwidth * 5, cardheight + BG_PADDING, 4.0f, ORANGE);
	}

	// Draw Pending card counters
	if (pending_blackjack_draws)
	{
		float posX = primaryuser.x + cardwidth + BG_PADDING;
		float posY = primaryuser.y - cardheight / 2 - BG_PADDING / 2;
		CP_Image_Draw(bgExtraDraw, posX, posY, (float)CP_Image_GetWidth(bgExtraDraw), (float)CP_Image_GetHeight(bgExtraDraw), 255);
		char buffer[3];
		sprintf_s(buffer, 3, "%d", pending_blackjack_draws);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		CP_Settings_TextSize(70.0f);
		CP_Font_DrawText(buffer, posX, posY);
	}


	if (singlePlayer) { // enlarge and view card function for singleplayer mode
		if (hovered != -1 && hovered != held && (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT))) {
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
			CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height); // translucent black background
			CP_Image_Draw(primaryhand[hovered].image, width / 2.0f, height / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
		}
	}

	if (gameTurnState != TURN_PLAYER) { // player turn logic
		Layout(x, current_handsize, primaryuser.x);
		for (int i = 0; i < current_handsize; i++) {
			CP_Image_Draw(back, x[i], height, cardwidth, cardheight, 255);
			
		}

		return;
	}


	float dt = CP_System_GetDt(); // delta time
	float mouse_x = CP_Input_GetMouseX(); // mouse x location
	float mouse_y = CP_Input_GetMouseY(); // mouse y location

	// card usage
	int boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	if (boardPos && held != -1 && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // check that user is holding a card
		if (primaryhand[held].ability <= 4)
		{
			if (GetPieceTypeFromBoardPosition(boardPos) == EMPTY && isSummonOnValidPosition(boardPos, GetPieceByAbilityID(primaryhand[held].ability)))
				ability_use(primaryhand[held].ability, boardPos);
		}
		else if (primaryhand[held].ability >= 8 || primaryhand[held].ability == ability_swap)
		{
			if (GetPieceTypeFromBoardPosition(boardPos) != EMPTY && GetPieceTypeFromBoardPosition(boardPos) % 10 != 6
				&& GetPieceTypeFromBoardPosition(boardPos) != GetPieceByAbilityID(primaryhand[held].ability, GetPieceTypeFromBoardPosition(boardPos)))
				ability_use(primaryhand[held].ability, boardPos);
		}
		else
		{
			ability_use(primaryhand[held].ability, boardPos);
		}

	}

	//Remove 1 waiting reward only after its animation was added
	if (pending_blackjack_draws > 0)
	{
		if (Draw_To_Hand(current_handsize, primaryuser.x, primaryuser.y, 0) == true)
		{
			pending_blackjack_draws--;
		}
	}

	//Store the landed card here when its animation finishes
	Card landed;
	//If animation finished , put the landed card in this player's hand
	if (Update_Draw(&landed, 0) == true) { // card has landed in hand
		//Add the card to primary hand's next empty slot
		primaryhand[current_handsize] = landed; // increment handsize by adding drawn card
		//Increase hand size after adding the card
		++current_handsize;
	}

	int layout_count = current_handsize;
	if (Card_Arriving(0) == true)
	{
		layout_count++; //Leave 1 slot for the ability card still moving
	}

	// layout of cards on the x axis
	Layout(x, layout_count, primaryuser.x);

	// hand hover animations
	Hand_Update_Hover(x, mouse_x, mouse_y);
	Hand_Animate(dt);


	// check whether a card is being held and over the discard area
	// if both checks returns true, bool over_discard return true
	bool over_discard = (held != -1) && card_selection(primarydiscard.x, primarydiscard.y, discard_x, discard_y, mouse_x, mouse_y);

	// card removal
	if (over_discard && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // 
		blackjackAddCoin(0); // give the user a coin when card is removed
		Remove_Card(primaryhand, &current_handsize, held); // removal of card from hand
		held = -1; // reset held and hovered values
		hovered = -1;
		addPopupToGenerateAmount++;
		over_discard = false; // reset discard hover check
		Discard_Anim_Reset(); // reset discard animation
		Play_SFX(BJSFX_SELL);
	}
	if (held != -1) {
		Discard_Anim_Update(over_discard); // call for discard animation update if discard check is true
	}
	else {
		Discard_Anim_Reset(); // basically dont call for discard animation at all if discard check is false
	}


	// click and drag cards
	Mouse_Grab();


	// draw the card images to hand
	for (int i = 0; i < current_handsize; i++) {
		if (i != held && i != hovered) { // draw cards while none are hovered upon
			CP_Image_Draw(primaryhand[i].image, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}
	}
	if (hovered != -1 && hovered != held) { // draw a card that is hovered upon
		CP_Image_Draw(primaryhand[hovered].image, x[hovered], card_ymovement[hovered], cardwidth, cardheight, 255);
		if (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) { // enlarge and view card function for pvp mode
			zoom_primary_on = true;
			zoom_primary_image = primaryhand[hovered].image;
		}
		else
		{
			zoom_primary_on = false;
		}
	}


	// draw card image onto mouse
	if (held != -1 && !over_discard) {
		int boardPos;
		if (boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y))
		{
			if (primaryhand[held].ability <= 4)
			{
				DrawPiece(GetPieceByAbilityID(primaryhand[held].ability), boardSettings.squareSize, mouse_x, mouse_y, 0);
				DrawValidSummonArea(boardSettings, GetPieceByAbilityID(primaryhand[held].ability));
			}
			else if (primaryhand[held].ability == ability_swap)
			{
				Draw_Glow(mouse_x, mouse_y,200.0f, 200.0f, 4.0f, PURPLE);
				isSWAPActive = true;
			}
			else if (primaryhand[held].ability == ability_fireball)
			{
				Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, ORANGE);
				isAOEActive = true;
				isFlamesRunning = 1;
			}
			else if (primaryhand[held].ability == ability_extraturn)
			{
				Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, WHITE);
				isExtraTurnActive = 1;
			}
			else
			{
				PIECE_TYPE piece = GetPieceTypeFromBoardPosition(boardPos);
				if (piece != W_KING && piece != B_KING && piece != GetPieceByAbilityID(primaryhand[held].ability, piece))
					DrawPiece(GetPieceByAbilityID(primaryhand[held].ability, piece), boardSettings.squareSize, mouse_x, mouse_y, 0, 170);
				else
					Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, WHITE);
			}

		}
		else
		{
			isAOEActive = false;
			isSWAPActive = false;
			isExtraTurnActive = 0;
			isFlamesRunning = 0;
			Discard_Anim(mouse_x, mouse_y, primaryhand[held]); // discard anim is used to draw the held card at the mouse
		}

	}
	else
	{
		isAOEActive = false;
		isFlamesRunning = 0;
		isSWAPActive = false;
		isExtraTurnActive = 0;
	}


	if (over_discard && held != -1) { // if card is grabbed and within discard zone
		Discard_Anim(mouse_x, mouse_y, primaryhand[held]); // call function discard animation
	}

	int hoverPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	bool overPiece = hoverPos && GetPieceTypeFromBoardPosition(hoverPos) != EMPTY;
	Draw_Swap_Icon(boardSettings.squareSize * 0.9f, overPiece);

	Draw_Anim();

	Generate_AddPopup(CP_Random_RangeFloat(-10, 10) + primarydiscard.x, CP_Random_RangeFloat(-10, 10) + primarydiscard.y, 60.0f, 50.0f, 2.0f, CP_Color_Create(209, 160, 91, 255));
	Generate_Cross(boardSettings.positionX, boardSettings.positionY + (GRID / 2) * boardSettings.squareSize, 60.0f, GRID* boardSettings.squareSize, 8, 100.0f, 3.0f, CP_Color_Create(163, 73, 164, 120), isExtraTurnActive);
}

// Update the secondary hand. Bot rewards use automatic animations; two-player
// rewards retain the player's click-to-continue animation.
void card_logic_update_secondary(Board_Settings boardSettings, int automaticReward)
{
	

	if (!automaticReward)
	{
		CP_Settings_Fill(CP_Color_Create(162, 55, 62, 150));
		CP_Settings_NoStroke();
		CP_Graphics_DrawRect(secondarydiscard.x, secondarydiscard.y, discard_x, discard_y); // temporary square to show discard area
		CP_Image_Draw(bgDiscardIcon, secondarydiscard.x, secondarydiscard.y, CP_Image_GetWidth(bgDiscardIcon) * 0.8f, CP_Image_GetHeight(bgDiscardIcon) * 0.8f, 255);
	}

	if (gameTurnState == TURN_OPPONENT && !automaticReward)
	{
		
		Generate_Bubbles(secondaryuser.x, secondaryuser.y - cardheight / 2, 50.0f,
			cardwidth * 3, 5.0f, 10, 40.0f, 5.0f, CP_Color_Create(255, 127, 39, 255));
	}
		

	if (!automaticReward)
	CP_Image_Draw(bgCardBorder, secondaryuser.x, secondaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 4 - BG_PADDING, cardheight, 255);
	//CP_Image_Draw_ScaledBy9Slice(bgCardBorder, secondaryuser.x, secondaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 4 - BG_PADDING, cardheight, 255);


	if (gameTurnState == TURN_OPPONENT && !automaticReward)
	{
		Draw_Glow(secondaryuser.x, secondaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 5, cardheight + BG_PADDING, 4.0f, ORANGE);
	}
	

	// Draw Pending card counters
	if (pending_blackjack_draws_secondary && !automaticReward)
	{
		float posX = secondaryuser.x - cardwidth - BG_PADDING;
		float posY = secondaryuser.y - cardheight / 2 - BG_PADDING / 2;
		CP_Image_Draw(bgExtraDraw, posX, posY, (float)CP_Image_GetWidth(bgExtraDraw), (float)CP_Image_GetHeight(bgExtraDraw), 255);
		char buffer[3];
		sprintf_s(buffer, 3, "%d", pending_blackjack_draws_secondary);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		CP_Settings_TextSize(70.0f);
		CP_Font_DrawText(buffer, posX, posY);
	}


	//The secondary hand also returns early off turn , its pending wins wait for TURN_OPPONENT
	//The ability queue is shared , its completed output is consumed by whichever hand update is active
	if (gameTurnState != TURN_OPPONENT && !automaticReward) {  // player turn logic
		Layout(x_secondary, current_handsize_secondary, secondaryuser.x);
		for (int i = 0; i < current_handsize_secondary; i++) {
			CP_Image_Draw(back, x_secondary[i], height, cardwidth, cardheight, 255);
		}

		if (zoom_primary_on) { // enlarge and view card for player 1 hand, drawn at the very top
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
			CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height); // translucent black background
			CP_Image_Draw(zoom_primary_image, width / 2.0f, height / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
		}
		return;
	}


	float dt = CP_System_GetDt(); // delta time
	float mouse_x = CP_Input_GetMouseX(); // mouse x location
	float mouse_y = CP_Input_GetMouseY(); // mouse y location

	// card usage
	int boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	if (!automaticReward && boardPos && held_secondary != -1 && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // check that user is holding a card
		if (secondaryhand[held_secondary].ability <= 4)
		{
			if (GetPieceTypeFromBoardPosition(boardPos) == EMPTY && isSummonOnValidPosition(boardPos, GetPieceByAbilityID(secondaryhand[held_secondary].ability)))
				ability_use(secondaryhand[held_secondary].ability, boardPos);
		}
		else if (secondaryhand[held_secondary].ability >= 8 || secondaryhand[held_secondary].ability == ability_swap)
		{
			if (GetPieceTypeFromBoardPosition(boardPos) != EMPTY && GetPieceTypeFromBoardPosition(boardPos) % 10 != 6
				&& GetPieceTypeFromBoardPosition(boardPos) != GetPieceByAbilityID(secondaryhand[held_secondary].ability, GetPieceTypeFromBoardPosition(boardPos)))
				ability_use(secondaryhand[held_secondary].ability, boardPos);
		}
		else
		{
			ability_use(secondaryhand[held_secondary].ability, boardPos);
		}
	}

	//Remove 1 waiting reward only after its animation was added
	if (pending_blackjack_draws_secondary > 0)
	{
		if (Draw_To_Hand(current_handsize_secondary, secondaryuser.x, secondaryuser.y, automaticReward, 1) == true)
		{
			pending_blackjack_draws_secondary--;
		}
	}

	//Store the landed card here when its animation finishes
	Card landed;
	//If animation finished , put the landed card in this player's hand
	if (Update_Draw(&landed, 1) == true) {
		//Add the card to secondary hand's next empty slot
		secondaryhand[current_handsize_secondary] = landed;
		//Increase hand size after adding the card
		++current_handsize_secondary;
	}

	int layout_count = current_handsize_secondary;
	if (Card_Arriving(1) == true)
	{
		layout_count++; //Leave 1 slot for the card moving into secondary hand
	}

	// layout of cards on the x axis
	Layout(x_secondary, layout_count, secondaryuser.x);

	// hand hover animations
	Hand_Update_Hover_Secondary(x_secondary, mouse_x, mouse_y);
	Hand_Animate_Secondary(dt);


	// check whether a card is being held and over the discard area
	// if both checks returns true, bool over_discard return true
	bool over_discard = (held_secondary != -1) && card_selection(secondarydiscard.x, secondarydiscard.y, discard_x, discard_y, mouse_x, mouse_y);

	// card removal
	if (!automaticReward && over_discard && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // 
		blackjackAddCoin(1); // give the user a coin when card is removed
		Remove_Card(secondaryhand, &current_handsize_secondary, held_secondary); // removal of card from hand
		held_secondary = -1; // reset held and hovered values
		hovered_secondary = -1;
		over_discard = false; // reset discard hover check
		addPopupToGenerateAmount++;
		Discard_Anim_Reset(); // reset discard animation
		Play_SFX(BJSFX_SELL);
	}
	if (!automaticReward && held_secondary != -1) {
		Discard_Anim_Update(over_discard); // call for discard animation update if discard check is true
	}
	else if (!automaticReward) {
		Discard_Anim_Reset(); // basically dont call for discard animation at all if discard check is false
	}

	

	// click and drag cards
	if (!automaticReward)
	{
		Mouse_Grab_Secondary();
	}


	// draw the card images to hand
	if (!automaticReward) {
		for (int i = 0; i < current_handsize_secondary; i++) {
			if (i != held_secondary && i != hovered_secondary) { // draw cards while none are hovered upon
				CP_Image_Draw(secondaryhand[i].image, x_secondary[i], card_ymovement_secondary[i], cardwidth, cardheight, 255);
			}
		}
	}

	if (!automaticReward) {
		if (hovered_secondary != -1 && hovered_secondary != held_secondary) { // draw a card that is hovered upon
			CP_Image_Draw(secondaryhand[hovered_secondary].image, x_secondary[hovered_secondary], card_ymovement_secondary[hovered_secondary], cardwidth, cardheight, 255);
			if (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) { // enlarge and view card
				CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
				CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height); // translucent black background
				CP_Image_Draw(secondaryhand[hovered_secondary].image, width / 2.0f, height / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
				zoom_primary_on = true;
			}
		}
	}

	// draw card image onto mouse
	if (held_secondary != -1 && !over_discard) {
	int boardPos;
		if (boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y))
		{
			if (secondaryhand[held_secondary].ability <= 4)
			{
				DrawPiece(GetPieceByAbilityID(secondaryhand[held_secondary].ability), boardSettings.squareSize, mouse_x, mouse_y, 0);
				DrawValidSummonArea(boardSettings, GetPieceByAbilityID(secondaryhand[held_secondary].ability));
			}
			else if (secondaryhand[held_secondary].ability == ability_swap)
			{
				Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, PURPLE);
				isSWAPActive = true;
			}
			else if (secondaryhand[held_secondary].ability == ability_fireball)
			{
				Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, ORANGE);
				isAOEActive = true;
				isFlamesRunning = 1;
			}
			else if (secondaryhand[held_secondary].ability == ability_extraturn)
			{
				Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, WHITE);
				isExtraTurnActive = 1;
			}
			else
			{
				PIECE_TYPE piece = GetPieceTypeFromBoardPosition(boardPos);
				if (piece != W_KING && piece != B_KING && piece != GetPieceByAbilityID(secondaryhand[held_secondary].ability, piece))
					DrawPiece(GetPieceByAbilityID(secondaryhand[held_secondary].ability, piece), boardSettings.squareSize, mouse_x, mouse_y, 0, 170);
				else
					Draw_Glow(mouse_x, mouse_y, 200.0f, 200.0f, 4.0f, WHITE);
			}
		}
		else
		{
			isAOEActive = false;
			isSWAPActive = false;
			isExtraTurnActive = 0;
			isFlamesRunning = 0;
			Discard_Anim(mouse_x, mouse_y, secondaryhand[held_secondary]); // discard anim is used to draw the held card at the mouse
		}
	}
	else
	{
		isAOEActive = false;
		isSWAPActive = false;
		isExtraTurnActive = 0;
		isFlamesRunning = 0;
	}


	if (over_discard && held_secondary != -1) { // if card is grabbed and within discard zone
		Discard_Anim(mouse_x, mouse_y, secondaryhand[held_secondary]); // call function discard animation
	}

	int hoverPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	bool overPiece = hoverPos && GetPieceTypeFromBoardPosition(hoverPos) != EMPTY;
	Draw_Swap_Icon(boardSettings.squareSize * 0.9f, overPiece);

	if (!automaticReward) {
		Draw_Anim();
	}

	Generate_AddPopup(CP_Random_RangeFloat(-10,10) + secondarydiscard.x, CP_Random_RangeFloat(-10, 10) + secondarydiscard.y, 60.0f, 50.0f, 2.0f, CP_Color_Create(209, 160, 91, 255));
	Generate_Cross(boardSettings.positionX, boardSettings.positionY + (GRID / 2) * boardSettings.squareSize, 60.0f, GRID * boardSettings.squareSize, 8, 100.0f, 3.0f, CP_Color_Create(163, 73, 164, 120), isExtraTurnActive);
}

//void card_logic_update_player2(Board_Settings boardSettings)
//{
//	card_logic_update_secondary(boardSettings, false);
//}
//
//void card_logic_update_bot(Board_Settings boardSettings)
//{
//	card_logic_update_secondary(boardSettings, true);
//}

void card_logic_exit(void)
{
	//Clear the animation queue first so it cannot draw a card image after that image has been freed
	Reset_Draw(); //Stop using card images before freeing them

	for (int i = 0; i < deck_size; i++) {
		CP_Image_Free(deck[i].image);
	}
	CP_Image_Free(back);

	CP_Image_Free(bgCardBorder);
	CP_Image_Free(bgDiscardIcon);
	CP_Image_Free(bgExtraDraw);
}

int bot_get_handsize()
{
	return current_handsize_secondary;
}

int bot_get_card_ability(int index)
{
	if (index >= 0 && index < current_handsize_secondary)
	{
		return secondaryhand[index].ability;
	}
	return -1;
}

void bot_use_card(int index, int boardPos)
{
	if (index >= 0 && index < current_handsize_secondary)
	{
		const abilityID ability = secondaryhand[index].ability;
		int swapTarget = 0;
		if (ability == ability_swap)
		{
			for (int row = 1; row <= 8 && swapTarget == 0; row++)
			{
				for (int column = 1; column <= 8; column++)
				{
					int candidate = row * 10 + column;
					PIECE_TYPE piece = GetPieceTypeFromBoardPosition(candidate);
					if (candidate != boardPos && piece != EMPTY && piece % 10 != 6)
					{
						swapTarget = candidate;
						break;
					}
				}
			}
		}

		held_secondary = index;
		ability_use(ability, boardPos);
		if (ability == ability_swap && swapTarget != 0)
		{
			CompleteBotSwap(boardPos, swapTarget);
		}
		held_secondary = -1;
	}
}
