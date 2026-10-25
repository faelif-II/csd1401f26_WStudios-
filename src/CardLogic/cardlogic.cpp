#include "cprocessing.h"
#include "cardlogic.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <list>

#define deck_size 6 // total deck size, number of cards present
#define initial_handsize 3 // starting hand size
#define max_handsize 5 // maximum hand size
#define cardwidth 200.0f // standard card size is 635 x 889
#define cardheight 280.0f // 200 x 280 is equivilant ratio

CP_Vector userhand; // define the area of where the user will hold their cards

float hand_width = 940.0f; // users hand width and height
float hand_height = 252.0f;

int width, height; // window width and height
float hand_movement = 500.0f; // card hover speed
float card_ymovement[max_handsize]; // individual card movement based on hover
float card_gap = -80.0f; // dist between each card in the hand
int held = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card
int current_handsize = 0; // adjustable handsize
unsigned int drawn = 0; // 
//Amount of Blackjack wins waiting to give an ability card
//Both Blackjack games give cards to the same ability hand for now
int pending_blackjack_draws = 0;


enum abilityID // assign each card a unique enum to label their ability name
{
	ability_summonrook,
	ability_summonbishop,
	ability_summonpawn,
	ability_summonknight,
	ability_summonqueen,
	ability_fireball
};

typedef struct // create type named "card"
{
	CP_Image image;
	const char* name;
	int numID;
	abilityID ability;
} Card;


Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)
// each deck[i] will contain exactly 1 image and a corresponding name

Card playerhand[max_handsize]; // player 1 hand
// Card playerhand2[max_handsize]; // for player 2

static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"../../Assets/Cards/Card_Summon_Rook_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Queen_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Pawn_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Knight_Placeholder.png",
	"../../Assets/Cards/Card_Summon_Bishop_Placeholder.png",
	"../../Assets/Cards/placeholder1.png"
};
static const char* card_names[deck_size] = { "rook", "queen", "pawn", "knight", "bishop", "placeholder1" }; // list of card names to be given
static const abilityID card_ability[deck_size] = { ability_summonrook, ability_summonqueen, ability_summonpawn, ability_summonknight, ability_summonbishop, ability_fireball };


// list of abilities that cards will do
void ability_use(abilityID id, int boardPos)
{
	std::list<int> boardPosList = GetNeighbourTiles(boardPos, 1);

	switch (id) {
	case ability_summonrook:
		AddPieceToBoard(B_ROOK, boardPos);
		break;
	case ability_summonbishop:
		printf("bishop");
		AddPieceToBoard(B_BISHOP, boardPos);
		break;
	case ability_summonknight:
		printf("knight");
		AddPieceToBoard(B_KNIGHT, boardPos);
		break;
	case ability_summonqueen:
		printf("queen");
		AddPieceToBoard(B_QUEEN, boardPos);
		break;
	case ability_summonpawn:
		AddPieceToBoard(B_PAWN, boardPos);
		break;
	case ability_fireball:
		for (int boardPos : boardPosList)
		{
			RemovePieceFromBoard(boardPos);
		}
		break;
	// add more ability types
	default:
		printf("error");
	}
}


void draw_deck_hand() // function for the drawing of cards
{
	if (current_handsize != max_handsize) {
		drawn = CP_Random_RangeInt(0, deck_size - 1); // gets a random card from deck
		playerhand[current_handsize] = deck[drawn]; // assigns the next card in the users hand as a random card from deck
		current_handsize++;
	}
}

//Save one ability card reward when the player wins Blackjack
void card_logic_award_blackjack_win(void)
{
	pending_blackjack_draws++; //Increase the amount of cards waiting to be drawn
}


// measurements to draw cards onto hand
void Layout(float x[])
{
	float row_width = (current_handsize * cardwidth) + ((current_handsize - 1) * card_gap); // calculate how wide row is based on number of cards in hand
	float first_card = (userhand.x - (row_width / 2.0f)) + (cardwidth / 2.0f); // calculate where first card will be placed
	// calculate where each card is supposed to be in initial draw
	for (int i = 0; i < current_handsize; i++) {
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
void Mouse_Grab(float x[], float mouse_x, float mouse_y)
{
	// pick up the card that mouse clicked on
	if (held == -1 && CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		for (int i = current_handsize - 1; i >= 0; i--) {
			if (card_selection(x[i], card_ymovement[i], cardwidth, cardheight, mouse_x, mouse_y)) {
				held = i; // grab the assigned card and put it in hand
				break;
			}
		}
	}

	// drop the card when mouse released
	if (CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) {
		held = -1;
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
	width = CP_System_GetWindowWidth();
	height = CP_System_GetWindowHeight();
	CP_Settings_RectMode(CP_POSITION_CENTER);


	// everything else
	userhand = CP_Vector_Set(width * 0.8f, height);
	// userhand2 = CP_Vector_Set(width * 0.2f, height);
	//playarea = CP_Vector_Set(width * 0.25f, height * 0.5f); // implement when doing single player
	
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

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card
		card_ymovement[i] = height;
	}
	
	// need have save state
	draw_deck_hand(); // build up player handsize, on iniit will be 3 cards
	draw_deck_hand();
	draw_deck_hand();

}


void card_logic_update(Board_Settings boardSettings)
{
	float dt = CP_System_GetDt(); // delta time
	float mouse_x = CP_Input_GetMouseX(); // mouse x location
	float mouse_y = CP_Input_GetMouseY(); // mouse y location

	float x[max_handsize] = { 0 }; // store each cards x position


	// card usage
	int boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y);
	if (boardPos && held != -1 && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // check that user is holding a card
		ability_use(playerhand[held].ability, boardPos);
		//Move the remaining cards left after using one
		//Stop before the last card because i + 1 reads the next card
		for (int i = held; i < current_handsize - 1; i++) {
			playerhand[i] = playerhand[i + 1];
		}
		current_handsize--;
	}

	//Draw a Blackjack reward card if one is waiting and the hand has space
	if (pending_blackjack_draws > 0 && current_handsize < max_handsize) {
		draw_deck_hand();           //Add one random ability card
		pending_blackjack_draws--; //One less reward waiting to be drawn
	}


	// layout of cards on the x axis
	Layout(x);


	// hand hover animations
	Hand_Update_Hover(x, mouse_x, mouse_y);
	Hand_Animate(dt);


	// click and drag cards
	Mouse_Grab(x, mouse_x, mouse_y);


	// draw card image onto mouse
	if (held != -1) {
		int boardPos;
		if (boardPos = MouseToBoardPosition(boardSettings, mouse_x, mouse_y))
		{
			if (playerhand[held].ability <= 4)
			{
				PIECE_TYPE ptype;
				switch (playerhand[held].ability)
				{
				case ability_summonrook:
					ptype = B_ROOK;
					break;
				case ability_summonbishop:
					ptype = B_BISHOP;
					break;
				case ability_summonknight:
					ptype = B_KNIGHT;
					break;
				case ability_summonpawn:
					ptype = B_PAWN;
					break;
				case ability_summonqueen:
					ptype = B_QUEEN;
					break;
				}
				DrawPiece(ptype, boardSettings.squareSize, mouse_x, mouse_y, 0);
			}
			else
			{
				switch (deck[held].ability)
				{
					case ability_fireball:
						isAOEActive = true;
				}
			}
			
		}
		else
		{
			isAOEActive = false;
			CP_Image_Draw(playerhand[held].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
		}
		
	}
	else
	{
		isAOEActive = false;
	}
	

	// drawing from deck mechanic
	//Space can still draw a card without a Blackjack win
	if (CP_Input_KeyTriggered(KEY_SPACE) && current_handsize != max_handsize) {
		draw_deck_hand();
	}


	// draw the card images to hand
	for (int i = 0; i < current_handsize; i++) {
		if (i != held && i != hovered) { // draw cards while none are hovered upon
			CP_Image_Draw(playerhand[i].image, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}
		if (hovered != -1 && hovered != held) { // draw a card that is hovered upon
			CP_Image_Draw(playerhand[hovered].image, x[hovered], card_ymovement[hovered], cardwidth, cardheight, 255);
		}
	}


	// assign weights to each ability card
	// player vs player need 2nd hand
	// 2nd player can just duplicate card_logic_update and call it a second time during vsplayergame.cpp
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
}
