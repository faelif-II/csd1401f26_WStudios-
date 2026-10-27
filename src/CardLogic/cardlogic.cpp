#include "cprocessing.h"
#include "cardlogic.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../Animation/animation.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <list>


CP_Vector primaryuser; // define the area of where the player 1 will hold their cards
CP_Vector secondaryuser; // define the area of where player 2 will hold their cards
CP_Image back = NULL;


float hand_width = 940.0f; // users hand width and height
float hand_height = 252.0f;


float width, height; // window width and height
float hand_movement = 500.0f; // card hover speed
float card_gap = -80.0f; // dist between each card in the hand


unsigned int drawn = 0; // drawn card from deck
unsigned int weight = 0; // weight for card rarity
int animation_finish = 0;


//static int drawing = 0; // state of whether a card is being drawn, 0 means no, 1 means in process
//static float fly_x, fly_y; // X and Y movement for drawn card
//int animation_stage = 0; // animation counter
//float cardwidth_change = cardwidth; // width and height movement for drawn card
//float cardheight_change = cardheight; // used for flip and hover effect


// primary player hand
float card_ymovement[max_handsize]; // individual card movement based on hover
int current_handsize = 0; // adjustable handsize
int held = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card


// secondary player hand
float card_ymovement_secondary[max_handsize]; // individual card movement based on hover
int current_handsize_secondary = 0; // adjustable handsize
int held_secondary = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered_secondary = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card

//Both Blackjack games give cards to the same ability hand for now
int pending_blackjack_draws = 0;
int pending_blackjack_draws_secondary = 0;


Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)
// each deck[i] will contain exactly 1 image and a corresponding name

Card primaryhand[max_handsize]; // player 1 hand
Card secondaryhand[max_handsize]; // for player 2

//Cards have to be ordered from lowest rarity to highest rarity
static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"../../Assets/Cards/Card_Summon_Rook_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Queen_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Pawn_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Knight_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Bishop_Placeholder.png",
	"../../Assets/Cards/placeholder1.png",
	"../../Assets/Cards/Card_Ability_Swap_Placeholder.png",
	"../../Assets/Cards/Card_Ability_ExtraTurn_Placeholder.png",
	"../../Assets/Cards/Card_Ability_PromotePawn_Placeholder.png",
	"../../Assets/Cards/Card_Ability_PromoteRook_Placeholder.png",
	"../../Assets/Cards/Card_Ability_PromoteBishop_Placeholder.png",
	"../../Assets/Cards/Card_Ability_PromoteKnight_Placeholder.png",
	"../../Assets/Cards/Card_Ability_PromoteQueen_Placeholder.png"
};
static const char* card_names[deck_size] = { 
	"rook",
	"queen",
	"pawn",
	"knight",
	"bishop",
	"placeholder1",
	"swap",
	"extraturn",
	"promotepawn",
	"promoterook",
	"promotebishop",
	"promoteknight",
	"promotequeen"
}; // list of card names to be given
static const abilityID card_ability[deck_size] = { 
	ability_summonrook, 
	ability_summonqueen, 
	ability_summonpawn, 
	ability_summonknight, 
	ability_summonbishop, 
	ability_fireball,
	ability_swap,
	ability_extraturn,
	ability_promotepawn,
	ability_promoterook,
	ability_promotebishop,
	ability_promoteknight,
	ability_promotequeen

};

PIECE_TYPE GetPieceByAbilityID(abilityID id, PIECE_TYPE ptype = EMPTY)
{

	switch (id) {
	case ability_summonrook:
		return (gameTurnState == TURN_PLAYER) ? B_ROOK : W_ROOK;
	case ability_promoterook:
		return (ptype >= 10) ? W_ROOK : B_ROOK;
	case ability_summonbishop:
		return (gameTurnState == TURN_PLAYER) ? B_BISHOP : W_BISHOP;
	case ability_promotebishop:
		return (ptype >= 10) ? W_BISHOP : B_BISHOP;
	case ability_summonknight:
		return (gameTurnState == TURN_PLAYER) ? B_KNIGHT : W_KNIGHT;
	case ability_promoteknight:
		return (ptype >= 10) ? W_KNIGHT : B_KNIGHT;
	case ability_summonqueen:
		return (gameTurnState == TURN_PLAYER) ? B_QUEEN : W_QUEEN;
	case ability_promotequeen:
		return (ptype >= 10) ? W_QUEEN : B_QUEEN;
	case ability_summonpawn:
		return (gameTurnState == TURN_PLAYER) ? B_FIRSTPAWN : W_FIRSTPAWN;
	case ability_promotepawn:
		return (ptype >= 10) ? W_FIRSTPAWN : B_FIRSTPAWN;
	default:
		return EMPTY;
	}
}

// list of abilities that cards will do
void ability_use(abilityID id, int boardPos)
{
	if (gameTurnState == TURN_PLAYER)
	{
		for (int i = held; i < max_handsize; i++) {
			primaryhand[i] = primaryhand[i + 1];
		}
		current_handsize--;
	}
	else
	{
		for (int i = held_secondary; i < max_handsize; i++) {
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
	case ability_promotequeen:
	case ability_summonpawn:
	case ability_promotepawn:
		AddPieceToBoard(GetPieceByAbilityID(id, GetPieceTypeFromBoardPosition(boardPos)), boardPos);
		break;
	case ability_fireball:
		for (int boardPos : boardPosList)
		{
			RemovePieceFromBoard(boardPos);
		}
		break;
	case ability_swap:
		StartSwap(boardPos);
		break;
	case ability_extraturn:
		moves++;
		break;
	// add more ability types
	default:
		printf("error");
	}
}


// free to assign card weights
void Card_Weight(int lowerLimit = 0, int upperLimit = deck_size - 1)
{
	drawn = CP_Random_RangeInt(lowerLimit, upperLimit); // 
	//switch (weight) {
	//case 1:
	//case 2:
	//case 3:
	//	drawn = CP_Random_RangeInt(0, 2);
	//	break;
	//case 4:
	//	drawn = CP_Random_RangeInt(3, 4);
	//	break;
	//case 5:
	//	drawn = 5;
	//	break;
	//default:
	//	printf("weightage error");
	//}
}


void Draw_To_Hand(int* handsize, Card userhand[], float x[]) // change primaryuser.x and y to be universal
{
	if (*handsize != max_handsize) {
		Card_Weight(0, 16);

		Layout(x, *handsize + 1, primaryuser.x);
		float target_x = x[*handsize]; // initialise where on the hand the card needs to land at
		float target_y = primaryuser.y;
		Start_Draw(handsize, target_x, target_y, deck[drawn]);
		animation_finish = 0;
	}
}


void Add_Card_Deck(int* handsize, Card userhand[])
{
	userhand[*handsize] = deck[drawn]; // assigns the next card in the users hand as a random card from deck
	++*handsize;
}

//Save one ability card reward when the player wins Blackjack
void card_logic_award_blackjack_win(int id)
{
	id ? pending_blackjack_draws++ : pending_blackjack_draws_secondary++; //Increase the amount of cards waiting to be drawn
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


// drawing of card from deck to hand
//void Update_Drawing(float dt)
//{
//	if (!drawing) {
//		return;
//	}
//
//	float next_x[max_handsize] = { 0 };
//	Layout(next_x, current_handsize + 1, primaryuser.x);
//	float target_x = next_x[current_handsize]; // initialise where on the hand the card needs to land at
//	float target_y = primaryuser.y;
//
//	if (Drawing_Anim(&fly_x, &fly_y, target_x, target_y, dt, &cardwidth_change, &cardheight_change)) { // call animation function
//		primaryhand[current_handsize] = deck[drawn]; // after animation returns add drawn card into hand
//		++current_handsize;
//		drawing = 0;
//	}
//}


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


// drawing of card from deck to hand
//void Update_Drawing_Secondary(float dt)
//{
//	if (!drawing) {
//		return;
//	}
//
//	float next_x[max_handsize] = { 0 };
//	Layout(next_x, current_handsize_secondary + 1, secondaryuser.x);
//	float target_x = next_x[current_handsize_secondary]; // initialise where on the hand the card needs to land at
//	float target_y = secondaryuser.y;
//
//	if (Drawing_Anim(&fly_x, &fly_y, target_x, target_y, dt, &cardwidth_change, &cardheight_change)) { // call animation function
//		secondaryhand[current_handsize_secondary] = deck[drawn]; // after animation returns add drawn card into hand
//		++current_handsize_secondary;
//		drawing = 0;
//	}
//}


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




void card_logic_init(void)
{
	current_handsize = 0;
	//Clear the waiting Blackjack rewards when starting a new chess game
	pending_blackjack_draws = 0;
	held = -1;
	hovered = -1;
	// necessary stuff
	width = (float)CP_System_GetWindowWidth();
	height = (float)CP_System_GetWindowHeight();
	CP_Settings_RectMode(CP_POSITION_CENTER);


	// everything else
	back = CP_Image_Load("../../Assets/Cards/back.png");
	primaryuser = CP_Vector_Set(width * 0.8f, height);
	secondaryuser = CP_Vector_Set(width * 0.2f, height);
	
	// loading up all images and naming each of them
	for (int i = 0; i < deck_size; i++) {
		deck[i].image = CP_Image_Load(card_files[i]); // assign a image to the selected deck slot, starts from deck 0 to wtv
		deck[i].name = card_names[i]; // assign a name to the selected deck slot
		deck[i].numID = i;
		deck[i].ability = card_ability[i]; // assign a ability name to the selected deck slot
		if (deck[i].image == NULL) { // troubleshoot if image does not load
			printf("failed to load %s\n", card_files[i]);
		}
	}

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for primary hand
		card_ymovement[i] = height;
	}

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for secondary hand
		card_ymovement_secondary[i] = height;
	}
	

	//Draw_To_Hand(&current_handsize, primaryhand); // build up player handsize, on iniit will be 3 cards
	//Draw_To_Hand(&current_handsize, primaryhand);
	//Draw_To_Hand(&current_handsize, primaryhand);

	//Draw_To_Hand(&current_handsize_secondary, secondaryhand); // build up secondary handsize
	//Draw_To_Hand(&current_handsize_secondary, secondaryhand);
	//Draw_To_Hand(&current_handsize_secondary, secondaryhand);
}


// player 1
void card_logic_update(Board_Settings boardSettings)
{
	float x[max_handsize] = { 0 }; // store each cards x position

	if (gameTurnState != TURN_PLAYER) { // player turn logic
		Layout(x, current_handsize, primaryuser.x);
		for (int i = 0; i < current_handsize; i++) {
			CP_Image_Draw(back, x[i], card_ymovement[i], cardwidth, cardheight, 255);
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
		else if(primaryhand[held].ability >= 8 || primaryhand[held].ability == ability_swap)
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

	//Draw a Blackjack reward card if one is waiting and the hand has space
	if (pending_blackjack_draws > 0 && current_handsize < max_handsize) {
		Draw_To_Hand(&current_handsize, primaryhand, x);//Add one random ability card
		pending_blackjack_draws--; //One less reward waiting to be drawn
	}
	//Update_Drawing(dt);


	//// drawing from deck mechanic
	//if (CP_Input_KeyTriggered(KEY_SPACE) && current_handsize != max_handsize) { // put blackjack win mechanic here
	//	Player_Primary_Hand();
	//}

	// layout of cards on the x axis
	Layout(x, current_handsize, primaryuser.x);


	// hand hover animations
	Hand_Update_Hover(x, mouse_x, mouse_y);
	Hand_Animate(dt);


	// click and drag cards
	Mouse_Grab();


	// draw card image onto mouse
	if (held != -1) {
		int boardPos;
		if (boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y))
		{
			if (primaryhand[held].ability <= 4)
			{
				DrawPiece(GetPieceByAbilityID(primaryhand[held].ability), boardSettings.squareSize, mouse_x, mouse_y, 0);
				DrawValidSummonArea(boardSettings, GetPieceByAbilityID(primaryhand[held].ability));
			}
			else
			{
				switch (primaryhand[held].ability)
				{
					case ability_fireball:
						isAOEActive = true;
						break;
				}
			}
			
		}
		else
		{
			CP_Image_Draw(primaryhand[held].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
		}
		
	}
	else
	{
		isAOEActive = false;
	}


	// draw the card images to hand
	for (int i = 0; i < current_handsize; i++) {
		if (i != held && i != hovered) { // draw cards while none are hovered upon
			CP_Image_Draw(primaryhand[i].image, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}
		if (hovered != -1 && hovered != held) { // draw a card that is hovered upon
			CP_Image_Draw(primaryhand[hovered].image, x[hovered], card_ymovement[hovered], cardwidth, cardheight, 255);
		}
	}
	if (animation_finish == 1) {
		Add_Card_Deck(&current_handsize, primaryhand);
		animation_finish = 0;
	}
}


// player 2
void card_logic_update_player2(Board_Settings boardSettings)
{
	float x_secondary[max_handsize] = { 0 }; // store each cards x position

	if (gameTurnState != TURN_OPPONENT) {  // player turn logic
		Layout(x_secondary, current_handsize_secondary, secondaryuser.x);
		for (int i = 0; i < current_handsize_secondary; i++) {
			CP_Image_Draw(back, x_secondary[i], card_ymovement_secondary[i], cardwidth, cardheight, 255);
		}

		return;
	}


	float dt = CP_System_GetDt(); // delta time
	float mouse_x = CP_Input_GetMouseX(); // mouse x location
	float mouse_y = CP_Input_GetMouseY(); // mouse y location


	// card usage
	int boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	if (boardPos && held_secondary != -1 && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // check that user is holding a card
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


	// drawing from deck mechanic
	if (CP_Input_KeyTriggered(KEY_SPACE) && current_handsize_secondary != max_handsize) { // put blackjack win mechanic here
		Draw_To_Hand(&current_handsize_secondary, secondaryhand, x_secondary);
	}
	// Update_Drawing_Secondary(dt);


	// layout of cards on the x axis
	Layout(x_secondary, current_handsize_secondary, secondaryuser.x);


	// hand hover animations
	Hand_Update_Hover_Secondary(x_secondary, mouse_x, mouse_y);
	Hand_Animate_Secondary(dt);


	// click and drag cards
	Mouse_Grab_Secondary();


	// draw card image onto mouse
	if (held_secondary != -1) {
	int boardPos;
		if (boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y))
		{
			if (secondaryhand[held_secondary].ability <= 4)
			{
				DrawPiece(GetPieceByAbilityID(secondaryhand[held_secondary].ability), boardSettings.squareSize, mouse_x, mouse_y, 0);
				DrawValidSummonArea(boardSettings, GetPieceByAbilityID(secondaryhand[held].ability));
			}
			else
			{
				switch (secondaryhand[held_secondary].ability)
				{
				case ability_fireball:
					isAOEActive = true;
				}
			}
		}
		else
		{
			CP_Image_Draw(secondaryhand[held_secondary].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
		}
	}
	else
	{
		isAOEActive = false;
	}


// draw the card images to hand
	for (int i = 0; i < current_handsize_secondary; i++) {
		if (i != held_secondary && i != hovered_secondary) { // draw cards while none are hovered upon
			CP_Image_Draw(secondaryhand[i].image, x_secondary[i], card_ymovement_secondary[i], cardwidth, cardheight, 255);
		}
		if (hovered_secondary != -1 && hovered_secondary != held_secondary) { // draw a card that is hovered upon
			CP_Image_Draw(secondaryhand[hovered_secondary].image, x_secondary[hovered_secondary], card_ymovement_secondary[hovered_secondary], cardwidth, cardheight, 255);
		}


	}

	if (pending_blackjack_draws_secondary > 0 && current_handsize_secondary < max_handsize) {
		Player_Secondary_Hand();//Add one random ability card
		pending_blackjack_draws_secondary--; //One less reward waiting to be drawn
	}

}

//void card_logic_update_player2(void)
//{
//
//}

void card_logic_exit(void)
{
	for (int i = 0; i < deck_size; i++) {
		CP_Image_Free(deck[i].image);
	}
	CP_Image_Free(back);
}
