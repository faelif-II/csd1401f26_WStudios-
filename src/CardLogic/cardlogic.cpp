#include "cprocessing.h"
#include "cardlogic.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../Animation/animation.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <list>

#define deck_size 6 // total deck size, number of cards present
#define initial_handsize 3 // starting hand size
#define max_handsize 5 // maximum hand size
#define cardwidth 200.0f // standard card size is 635 x 889
#define cardheight 280.0f // 200 x 280 is equivilant ratio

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


static int drawing = 0; // state of whether a card is being drawn, 0 means no, 1 means in process
static float fly_x, fly_y; // X and Y movement for drawn card
int animation_stage = 0; // animation counter
float cardwidth_change = cardwidth; // width and height movement for drawn card
float cardheight_change = cardheight; // used for flip and hover effect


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

Card primaryhand[max_handsize]; // player 1 hand
Card secondaryhand[max_handsize]; // for player 2

//Cards have to be ordered from lowest rarity to highest rarity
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

PIECE_TYPE GetPieceByAbilityID(abilityID id)
{
	switch (id) {
	case ability_summonrook:
		return B_ROOK;
	case ability_summonbishop:
		return B_BISHOP;
	case ability_summonknight:
		return B_KNIGHT;
	case ability_summonqueen:
		return B_QUEEN;
	case ability_summonpawn:
		return B_PAWN;
	default:
		return EMPTY;
	}
}

// list of abilities that cards will do
void ability_use(abilityID id, int boardPos)
{
	std::list<int> boardPosList = GetNeighbourTiles(boardPos, 1);

	switch (id) {
	case ability_summonrook:
		AddPieceToBoard(B_ROOK, boardPos);
		break;
	case ability_summonbishop:
		AddPieceToBoard(B_BISHOP, boardPos);
		break;
	case ability_summonknight:
		AddPieceToBoard(B_KNIGHT, boardPos);
		break;
	case ability_summonqueen:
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


// free to assign card weights
void Card_Weight()
{
	weight = CP_Random_RangeInt(1, 5); // 
	switch (weight) {
	case 1:
	case 2:
	case 3:
		drawn = CP_Random_RangeInt(0, 2);
		break;
	case 4:
		drawn = CP_Random_RangeInt(3, 4);
		break;
	case 5:
		drawn = 5;
		break;
	default:
		printf("weightage error");
	}
}


void Start_Draw()
{
	if (!drawing && current_handsize != max_handsize && gameTurnState == TURN_PLAYER) {
		Card_Weight();
		fly_x = width / 2.0f;
		fly_y = height;
		animation_stage = 0;
		drawing = 1;
		cardwidth_change = cardwidth;
		cardheight_change = cardheight;
	}
	if (!drawing && current_handsize_secondary != max_handsize && gameTurnState == TURN_OPPONENT) {
		Card_Weight();
		fly_x = width / 2.0f;
		fly_y = height;
		animation_stage = 0;
		drawing = 1;
		cardwidth_change = cardwidth;
		cardheight_change = cardheight;
	}
}


// full animation of card drawing
int Drawing_Anim(float* x, float* y, float resting_x, float resting_y, float dt, float* change_w, float* change_h)
{
	float movespeed = 800.0f * dt; // movement speed of card
	float flipspeed = 500.0f * dt; // flipping speed of card
	float increase = 10.0f * dt; // hover expand speed

	float target_x = resting_x;
	float target_y = resting_y;

	if (animation_stage == 1) { // step 1 is the back card flipping over
		*change_w -= flipspeed;
		if (*change_w <= 0.0f) {
			*change_w = 0.0f; // limit the back card
			animation_stage = 2; // transition to step 2
		}
	}

	if (animation_stage == 2) { // step 2 is the front card freezing in center of screen
		if (*change_w < cardwidth) { // expands the front card until it is the standard size
			*change_w += flipspeed;
			if (*change_w >= cardwidth) {
				*change_w = cardwidth; // limit the front card
			}
		}
		else { // once front card is standard size, freezes it in place
			float target_w = cardwidth;
			float target_h = cardheight;

			if (card_selection(width / 2.0f, height / 2.5f, *change_w, *change_h, CP_Input_GetMouseX(), CP_Input_GetMouseY())) { // hover effect
				target_w = 400.0f;
				target_h = 560.0f;
			}
			*change_w += (target_w - *change_w) * increase;
			*change_h += (target_h - *change_h) * increase;

			if (*change_w > 400.0f) *change_w = 400.0f; // limit how big the card can become
			if (*change_w < cardwidth)  *change_w = cardwidth;
			if (*change_h > 560.0f) *change_h = 560.0f;
			if (*change_h < cardheight) *change_h = cardheight;

			if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) { // click on the card to add it to hand
				animation_stage = 3; // transition to step 3
			}
		}
	}

	if (animation_stage == 0) { // step 0 is the initial drawing of back card from bottom of screen to middle
		target_x = width / 2.0f;
		target_y = height * 0.4f;
	}

	if (animation_stage == 3) { // step 3 is the front card moving from center of screen to hand
		*change_w += (cardwidth - *change_w) * increase;
		*change_h += (cardheight - *change_h) * increase;
	}

	float dx = target_x - *x; // objects distance from final point on X axis
	float dy = target_y - *y; // objects distance from final point on Y axis
	float dist = sqrtf(dx * dx + dy * dy); // straight line dist between 2 points	

	if (dist <= movespeed) { // hard define desired X, Y, width, and height once card is close enough to hand
		*x = target_x;
		*y = target_y;
		if (animation_stage == 0) { // starts the animation
			animation_stage = 1;
			return 0;
		}
		*change_w = cardwidth;
		*change_h = cardheight;
		animation_stage = 0;
		return 1;
	}

	if (animation_stage == 0 || animation_stage == 3) { // store the X Y movement of the card as it transitions between stages
		*x += dx / dist * movespeed;
		*y += dy / dist * movespeed;
	}
	return 0;
}


// function for the drawing of cards to player 1 hand
void Player_Primary_Hand()
{
	if (current_handsize != max_handsize) {
		Card_Weight();
		primaryhand[current_handsize] = deck[drawn]; // assigns the next card in the users hand as a random card from deck

		++current_handsize;
	}
}


// function for the drawing of cards to player 2 hand
void Player_Secondary_Hand()
{
	if (current_handsize_secondary != max_handsize) {
		Card_Weight();
		secondaryhand[current_handsize_secondary] = deck[drawn]; // assigns the next card in the users hand as a random card from deck

		++current_handsize_secondary;
	}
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
void Update_Drawing(float dt)
{
	if (!drawing) {
		return;
	}

	float next_x[max_handsize] = { 0 };
	Layout(next_x, current_handsize + 1, primaryuser.x);
	float target_x = next_x[current_handsize]; // initialise where on the hand the card needs to land at
	float target_y = primaryuser.y;

	if (Drawing_Anim(&fly_x, &fly_y, target_x, target_y, dt, &cardwidth_change, &cardheight_change)) { // call animation function
		primaryhand[current_handsize] = deck[drawn]; // after animation returns add drawn card into hand
		++current_handsize;
		drawing = 0;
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


// drawing of card from deck to hand
void Update_Drawing_Secondary(float dt)
{
	if (!drawing) {
		return;
	}

	float next_x[max_handsize] = { 0 };
	Layout(next_x, current_handsize_secondary + 1, secondaryuser.x);
	float target_x = next_x[current_handsize_secondary]; // initialise where on the hand the card needs to land at
	float target_y = secondaryuser.y;

	if (Drawing_Anim(&fly_x, &fly_y, target_x, target_y, dt, &cardwidth_change, &cardheight_change)) { // call animation function
		secondaryhand[current_handsize_secondary] = deck[drawn]; // after animation returns add drawn card into hand
		++current_handsize_secondary;
		drawing = 0;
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




void card_logic_init(void)
{
	// necessary stuff
	width = (float)CP_System_GetWindowWidth();
	height = (float)CP_System_GetWindowHeight();
	CP_Settings_RectMode(CP_POSITION_CENTER);


	// everything else
	back = CP_Image_Load("../../Assets/Cards/back.png");
	primaryuser = CP_Vector_Set(width * 0.8f, height);
	secondaryuser = CP_Vector_Set(width * 0.2f, height);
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

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for primary hand
		card_ymovement[i] = height;
	}

	for (int i = 0; i < max_handsize; i++) { // assign y axis to each indiv card for secondary hand
		card_ymovement_secondary[i] = height;
	}
	
	// TODO save state
	Player_Primary_Hand(); // build up player handsize, on iniit will be 3 cards
	Player_Primary_Hand();
	Player_Primary_Hand();


	Player_Secondary_Hand(); // build up secondary handsize
	Player_Secondary_Hand();
	Player_Secondary_Hand();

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
		ability_use(primaryhand[held].ability, boardPos);
		for (int i = held; i < max_handsize; i++) {
			primaryhand[i] = primaryhand[i + 1];
  
		if (playerhand[held].ability <= 4 && GetPieceTypeFromBoardPosition(boardPos) == EMPTY && isSummonOnValidPosition(boardPos, GetPieceByAbilityID(playerhand[held].ability)))
		{
			ability_use(playerhand[held].ability, boardPos);
			for (int i = held; i < max_handsize; i++) {
				playerhand[i] = playerhand[i + 1];
			}
			current_handsize--;
		}
		else if (playerhand[held].ability > 4)
		{
			ability_use(playerhand[held].ability, boardPos);
			for (int i = held; i < max_handsize; i++) {
				playerhand[i] = playerhand[i + 1];
			}
			current_handsize--;
		}
		current_handsize--;
	}


	// drawing from deck mechanic
	if (CP_Input_KeyTriggered(KEY_SPACE) && current_handsize != max_handsize) { // put blackjack win mechanic here
		Start_Draw();
	}
	Update_Drawing(dt);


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
				PIECE_TYPE ptype;
				switch (primaryhand[held].ability)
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
				DrawValidSummonArea(boardSettings, ptype);
			}
			else
			{
				switch (playerhand[held].ability)
				{
					case ability_fireball:
						isAOEActive = true;
				}
			}
			
		}
		else
		{
			CP_Image_Draw(primaryhand[held].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
		}
		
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

	// drawing of card based on animation stage
	if (drawing && animation_stage == 0) CP_Image_Draw(back, fly_x, fly_y, cardwidth, cardheight, 255);
	if (drawing && animation_stage == 1) CP_Image_Draw(back, width / 2.0f, height * 0.4f, cardwidth_change, cardheight, 255);
	if (drawing && animation_stage == 2) CP_Image_Draw(deck[drawn].image, width / 2.0f, height * 0.4f, cardwidth_change, cardheight_change, 255);
	if (drawing && animation_stage == 3) CP_Image_Draw(deck[drawn].image, fly_x, fly_y, cardwidth_change, cardheight_change, 255);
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
		ability_use(secondaryhand[held].ability, boardPos);
		for (int i = held_secondary; i < max_handsize; i++) {
			secondaryhand[i] = secondaryhand[i + 1];
		}
		current_handsize_secondary--;
	}


	// drawing from deck mechanic
	if (CP_Input_KeyTriggered(KEY_SPACE) && current_handsize_secondary != max_handsize) { // put blackjack win mechanic here
		Start_Draw();
	}
	Update_Drawing_Secondary(dt);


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
				PIECE_TYPE ptype;
				switch (secondaryhand[held_secondary].ability)
				{
				case ability_summonrook:
					ptype = W_ROOK;
					break;
				case ability_summonbishop:
					ptype = W_BISHOP;
					break;
				case ability_summonknight:
					ptype = W_KNIGHT;
					break;
				case ability_summonpawn:
					ptype = W_PAWN;
					break;
				case ability_summonqueen:
					ptype = W_QUEEN;
					break;
				}
				DrawPiece(ptype, boardSettings.squareSize, mouse_x, mouse_y, 0);
			}

		}
		else
		{
			CP_Image_Draw(secondaryhand[held_secondary].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
		}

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


	// drawing of card based on animation stage
	if (drawing && animation_stage == 0) CP_Image_Draw(back, fly_x, fly_y, cardwidth, cardheight, 255);
	if (drawing && animation_stage == 1) CP_Image_Draw(back, width / 2.0f, height * 0.4f, cardwidth_change, cardheight, 255);
	if (drawing && animation_stage == 2) CP_Image_Draw(deck[drawn].image, width / 2.0f, height * 0.4f, cardwidth_change, cardheight_change, 255);
	if (drawing && animation_stage == 3) CP_Image_Draw(deck[drawn].image, fly_x, fly_y, cardwidth_change, cardheight_change, 255);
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
