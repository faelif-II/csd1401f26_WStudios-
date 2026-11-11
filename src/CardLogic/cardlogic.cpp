#include "cprocessing.h"
#include "cardlogic.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../Animation/animation.h"
#include "../../blackjackengine.h"
#include "../History/history.h"
#include "../VFX/vfx.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
// #include <list>


CP_Vector primaryuser; // define the area of where the player 1 will hold their cards
CP_Vector secondaryuser; // define the area of where player 2 will hold their cards
CP_Image back = NULL;
CP_Font RockSalt;
CP_Vector primarydiscard;
CP_Vector secondarydiscard;


float hand_width = 940.0f; // users hand width and height
float hand_height = 252.0f;


float width, height; // window width and height
float hand_movement = 500.0f; // card hover speed
float card_gap = -80.0f; // dist between each card in the hand


unsigned int drawn = 0; // drawn card from deck
unsigned int weight = 0; // weight for card rarity
float discard_x = 250.0f;
float discard_y = 250.0f;


// primary player hand
float card_ymovement[max_handsize]; // individual card movement based on hover
int current_handsize = 0; // adjustable handsize
int held = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card
static float x[max_handsize] = { 0 }; // store each cards x position


// secondary player hand
float card_ymovement_secondary[max_handsize]; // individual card movement based on hover
int current_handsize_secondary = 0; // adjustable handsize
int held_secondary = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card
int hovered_secondary = -1; // define what card is hovered over, -1 means no card, 0 1 2 etc means have card
static float x_secondary[max_handsize] = { 0 }; // store each cards x position


//Own turn wins wait for a draw animation , each player has their own rewards
//These numbers count rewards waiting to be delivered , they do not count the cards already in a hand
int pending_blackjack_draws = 0;
int pending_blackjack_draws_secondary = 0;
//Off turn wins are kept separate so they never start an animation on the next turn
//If the hand is full , keep the instant reward here until there is space and still skip its animation


Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)
// each deck[i] will contain exactly 1 image and a corresponding name

Card primaryhand[max_handsize]; // player 1 hand
Card secondaryhand[max_handsize]; // for player 2
//Remember which hand owns the moving ability card , 1 is Black , 0 is White , -1 means no animation
//Only one ability card animation runs at a time , this owner stays the same even if another player wins
static int drawingPlayer = -1;
//Save the actual card because an opponent reward can change the shared drawn number while this card is moving
//A Card stores its image , name , number and ability , {} clears those values before the first draw
static Card drawingCard = {};

const char* bgCardBorderPath = "Assets/Background/Background_Card_Border.png";
CP_Image bgCardBorder;

//Cards have to be ordered from lowest rarity to highest rarity
static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"../../Assets/Cards/Summon_Card_Rook.png",
	"../../Assets/Cards/Summon_Card_Bishop.png",
	"../../Assets/Cards/Summon_Card_Pawn.png",
	"../../Assets/Cards/Summon_Card_Knight.png",
	"../../Assets/Cards/Summon_Card_Queen.png",
	"../../Assets/Cards/placeholder1.png",
	"../../Assets/Cards/Card_Ability_Swap_Placeholder.png",
	"../../Assets/Cards/Card_Ability_ExtraTurn_Placeholder.png",
	"../../Assets/Cards/Ability_Card_ChangePawn.png",
	"../../Assets/Cards/Ability_Card_ChangeRook.png",
	"../../Assets/Cards/Ability_Card_ChangeBishop.png",
	"../../Assets/Cards/Ability_Card_ChangeKnight.png",
	"../../Assets/Cards/Ability_Card_ChangeQueen.png"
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
	//default:
		//printf("error");
	}

	// Write to message board
	if (id != ability_swap)
	{
		char buffer[HISTORY_MAXMESSAGE_LENGTH];
		sprintf_s(buffer, 40, "[%s] used [%s] at [%c%d]",
			gameTurnState == TURN_PLAYER ? "PLAYER" : "OPPONENT", card_names[(int)id]
			, 'a' + boardPos / 10 - 1, boardPos % 10);
		LogHistoryMessage(buffer);
	}

}


// free to assign card weights
void Card_Weight(int lowerLimit = 0, int upperLimit = deck_size - 1)
{
	drawn = CP_Random_RangeInt(lowerLimit, upperLimit); // 
}


// drawing card from deck to hand start point
void Draw_To_Hand(int* handsize, float center_x, float rest_y)
{
	int waiting = Cards_In_Queue(); // number of cards in draw queue
	if (*handsize + waiting >= max_handsize) return; // ensure handsize cannot be drawn past limit
	
	Card_Weight(); // call card weight to get a weight value, which determines what card is to be drawn
	float next_x[max_handsize] = { 0 }; // initialise x axis of cards to be zero
	Layout(next_x, *handsize + waiting + 1, center_x); // pass values to layout which returns measurements for exact areas the cards have to be in
	float target_x = next_x[*handsize + waiting]; // initialise where on the hand the card needs to land at
	Start_Draw(handsize, target_x, rest_y, deck[drawn]);
}


// first initialisation when new game starts
// drawing of a single card into user hand
void DrawWithoutAnimation(int player, int upperlimit = 0, int lowerlimit = deck_size - 1)
{
	Card_Weight(upperlimit, lowerlimit);
	player ? primaryhand[current_handsize] = deck[drawn] : secondaryhand[current_handsize_secondary] = deck[drawn];
	player ? current_handsize++ : current_handsize_secondary++;
}

static bool handHasSpace(int handsize, int playerId)
{
		//handsize is a local copy , adding 1 here does not change the real hand size
		//Example , 4 cards in the hand and 1 moving card use all 5 slots , so this hand has no space
		if (drawingPlayer == playerId) handsize++;
		//Return true if there is a free slot , false if the actual and moving cards already fill the hand
		return handsize < max_handsize;
}

//Save one ability card reward when the player wins Blackjack
void card_logic_award_blackjack_win(int id)
{
	//Choose animation or instant delivery when the win happens , not when the player's next turn starts
	//id is the ability hand ID , 1 means Black's right hand and 0 means White's left hand
	//These IDs select a hand , gameTurnState separately tells us whose chess turn it is
	if (id == 1) {
		//A Black win during Black's turn waits for an animation , a Black win during White's turn waits for direct delivery
		pending_blackjack_draws++;
		//else pending_blackjack_instant_draws++;
	}
	else {
		pending_blackjack_draws_secondary++;
		//else pending_blackjack_instant_draws_secondary++;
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

//Put the moving card in its own hand when it arrives or its player's turn ends
static void finishAbilityDraw(void)
{
	//-1 means there is no moving ability card to finish
	if (drawingPlayer == -1) return;
	//Compare the saved card owner with the current turn , not with whichever player won most recently
	bool ownTurn = drawingPlayer == 1 ? gameTurnState == TURN_PLAYER : gameTurnState == TURN_OPPONENT;
	//Keep waiting only while the card is unfinished AND it is still the owner's turn
	//If the animation finished or the turn changed , continue below and put the saved card into its hand
	if (animation_finish != 1 && ownTurn) return;

	//Use the saved card and owner , an opponent reward must not replace either of them
	//The space check reserved one slot for this card when the animation started
	//Use the current hand count as the next empty position , then ++ increases the count after storing the card
	if (drawingPlayer == 1) primaryhand[current_handsize++] = drawingCard;
	else secondaryhand[current_handsize_secondary++] = drawingCard;
	//Release the animation owner so another waiting reward is allowed to start
	drawingPlayer = -1;
	//Clear the temporary card data , the hand already contains the card we copied above
	drawingCard = {};
	Reset_Draw(); //Stop the finished animation or quietly finish it when the turn changes
}

////Check both players before the turn checks below can return early
//static void updateBlackjackRewards(void)
//{
//	//Finish or quietly complete the previous card before trying to start another reward
//	finishAbilityDraw();
//	//Temporary positions for a new draw , Draw_To_Hand copies the chosen destination into the animation request
//	float cardPositions[max_handsize] = {};
//
//	//Off turn wins add cards directly , even when the other player has a draw animation running
//	//while delivers all waiting instant rewards that fit , a full hand leaves the remaining rewards waiting
//	while (pending_blackjack_instant_draws > 0 && handHasSpace(current_handsize, 1)) {
//		//Add one random ability card to Black's right hand without calling Start_Draw
//		DrawWithoutAnimation(1);
//		//Remove one waiting reward only after the card has been added
//		pending_blackjack_instant_draws--;
//	}
//	while (pending_blackjack_instant_draws_secondary > 0 && handHasSpace(current_handsize_secondary, 0)) {
//		//White uses its own counter and left hand , this also runs during Black's turn
//		DrawWithoutAnimation(0);
//		pending_blackjack_instant_draws_secondary--;
//	}
//
//	//Black plays an animation on Black's turn , otherwise add the waiting card directly
//	if (pending_blackjack_draws > 0 && handHasSpace(current_handsize, 1)) {
//		if (gameTurnState == TURN_PLAYER) {
//			//Draw_To_Hand returns false if an animation is busy , only subtract the reward when it returns true
//			//if (Draw_To_Hand(&current_handsize, primaryhand, cardPositions)) pending_blackjack_draws--;
//		}
//		else {
//			//Black won on an earlier Black turn but the turn changed before this reward could animate
//			//Give the card directly now so an old animation does not start during White's turn
//			//DrawWithoutAnimation(0);
//			pending_blackjack_draws--;
//		}
//	}
//	//White follows the same rule and uses White's left hand for the animation
//	if (pending_blackjack_draws_secondary > 0 && handHasSpace(current_handsize_secondary, 0)) {
//		if (gameTurnState == TURN_OPPONENT) {
//			//Start White's animation only on White's turn , leave the reward waiting if another card is moving
//			//if (Draw_To_Hand(&current_handsize_secondary, secondaryhand, cardPositions)) pending_blackjack_draws_secondary--;
//		}
//		else {
//			//If White's turn ended before delivery , give the card directly without an animation
//			//DrawWithoutAnimation(1);
//			pending_blackjack_draws_secondary--;
//		}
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


void card_logic_init(void)
{
	//Both players start a new chess game with empty ability hands
	current_handsize = 0;
	current_handsize_secondary = 0;
	//Clear the waiting Blackjack rewards when starting a new chess game
	//Clear both animated counters and both instant counters so rewards cannot carry over from the previous game
	pending_blackjack_draws = 0;
	pending_blackjack_draws_secondary = 0;
	//Clear the saved animation owner and card before resetting the shared animation queue
	drawingPlayer = -1;
	drawingCard = {};
	Reset_Draw(); //A draw from the previous chess game must not restart here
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
	back = CP_Image_Load("../../Assets/Cards/Card_Back.png");
	RockSalt = CP_Font_Load("../../Assets/RockSalt-Regular.ttf");
	primaryuser = CP_Vector_Set(width * 0.8f, height);
	secondaryuser = CP_Vector_Set(width * 0.2f, height);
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
}


// player 1
void card_logic_update(Board_Settings boardSettings)
{
	CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255));
	CP_Graphics_DrawRect(primarydiscard.x, primarydiscard.y, discard_x, discard_y); // temporary square to show discard area

	//This runs before the early return below so an off turn player can still receive a Blackjack reward
	//Call it once here for both hands , card_logic_update_player2 does not need to call it again
	//updateBlackjackRewards(); //Deliver rewards for either player on every turn
	float x[max_handsize] = { 0 }; // store each cards x position

	if (gameTurnState == TURN_PLAYER)
		Generate_Bubbles(primaryuser.x, primaryuser.y - cardheight / 2, 50.0f,
		cardwidth * 3, 5.0f, 10, 40.0f, 5.0f, CP_Color_Create(255, 127, 39, 255));

	CP_Image_Draw_ScaledBy9Slice(bgCardBorder, primaryuser.x, primaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 4, cardheight, 255);

	

	if (gameTurnState == TURN_PLAYER) 
		Draw_Glow(primaryuser.x, primaryuser.y - cardheight / 2 + BG_PADDING, 
			cardwidth * 5, cardheight + BG_PADDING, 4.0f, CP_Color_Create(255, 127, 39, 255));

	if (gameTurnState != TURN_PLAYER) { // player turn logic
		Layout(x, current_handsize, primaryuser.x);
		for (int i = 0; i < current_handsize; i++) {
			CP_Image_Draw(back, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}

	if (gameTurnState != TURN_PLAYER) { // player turn logic
		return;
	}

	if (gameTurnState != TURN_OPPONENT) {  // player turn logic
		Layout(x_secondary, current_handsize_secondary, secondaryuser.x);
		for (int i = 0; i < current_handsize_secondary; i++) { // drawing of the other players hand first so it will be the bottom layer
			CP_Image_Draw(back, x_secondary[i], card_ymovement_secondary[i], cardwidth, cardheight, 255);
		}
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
		Draw_To_Hand(&current_handsize, primaryuser.x, primaryuser.y);//Add one random ability card
		pending_blackjack_draws--; //One less reward waiting to be drawn
	}


	Card landed;
	if (Update_Draw(&landed)) { // card has landed in hand
		primaryhand[current_handsize] = landed; // increment handsize by adding drawn card
		++current_handsize;
	}

	int layout_count = current_handsize + (Card_Arriving() ? 1 : 0); // updating handsize based on when the card arrives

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
		blackjackAddCoin(1); // give the user a coin when card is removed
		Remove_Card(primaryhand, &current_handsize, held); // removal of card from hand
		held = -1; // reset held and hovered values
		hovered = -1;
		over_discard = false; // reset discard hover check
		Discard_Anim_Reset(); // reset discard animation
	}
	if (held != -1) {
		Discard_Anim_Update(over_discard); // call for discard animation update if discard check is true
	}
	else {
		Discard_Anim_Reset(); // basically dont call for discard animation at all if discard check is false
	}


	// click and drag cards
	Mouse_Grab();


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
			Discard_Anim(mouse_x, mouse_y, primaryhand[held]); // discard anim is used to draw the held card at the mouse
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
	}
	if (hovered != -1 && hovered != held) { // draw a card that is hovered upon
		CP_Image_Draw(primaryhand[hovered].image, x[hovered], card_ymovement[hovered], cardwidth, cardheight, 255);
		if (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) { // enlarge and view card
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
			CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height); // translucent black background
			CP_Image_Draw(primaryhand[hovered].image, width / 2.0f, height / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
		}
	}
	if (over_discard && held != -1) { // if card is grabbed and within discard zone
		Discard_Anim(mouse_x, mouse_y, primaryhand[held]); // call function discard animation
	}

	Draw_Anim();
}


// player 2
void card_logic_update_player2(Board_Settings boardSettings)
{
	CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255));
	CP_Graphics_DrawRect(secondarydiscard.x, secondarydiscard.y, discard_x, discard_y); // temporary square to show discard area

	if (gameTurnState == TURN_OPPONENT)
		Generate_Bubbles(secondaryuser.x, secondaryuser.y - cardheight / 2, 50.0f,
			cardwidth * 3, 5.0f, 10, 40.0f, 5.0f, CP_Color_Create(255, 127, 39, 255));

	CP_Image_Draw(bgCardBorder, secondaryuser.x, secondaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 4 - BG_PADDING, cardheight, 255);
	if (gameTurnState == TURN_OPPONENT)
		Draw_Glow(secondaryuser.x, secondaryuser.y - cardheight / 2 + BG_PADDING, cardwidth * 5, cardheight + BG_PADDING, 4.0f, CP_Color_Create(255, 127, 39, 255));

	if (gameTurnState != TURN_OPPONENT) {  // player turn logic
		Layout(x_secondary, current_handsize_secondary, secondaryuser.x);
		for (int i = 0; i < current_handsize_secondary; i++) {
			CP_Image_Draw(back, x_secondary[i], card_ymovement_secondary[i], cardwidth, cardheight, 255);
		}

	if (gameTurnState != TURN_OPPONENT) {  // player turn logic
		return;
	}

	if (gameTurnState != TURN_PLAYER) { // player turn logic
		Layout(x, current_handsize, primaryuser.x);
		for (int i = 0; i < current_handsize; i++) { // drawing of the other players hand first so it will be the bottom layer
			CP_Image_Draw(back, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}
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


	//Draw a Blackjack reward card if one is waiting and the hand has space
	if (pending_blackjack_draws_secondary > 0 && current_handsize_secondary < max_handsize) {
		Draw_To_Hand(&current_handsize_secondary, secondaryuser.x, secondaryuser.y);//Add one random ability card
		pending_blackjack_draws_secondary--; //One less reward waiting to be drawn
	}


	Card landed;
	if (Update_Draw(&landed)) {
		secondaryhand[current_handsize_secondary] = landed;
		++current_handsize_secondary;
	}

	int layout_count = current_handsize_secondary + (Card_Arriving() ? 1 : 0);


	// layout of cards on the x axis
	Layout(x_secondary, layout_count, secondaryuser.x);


	// hand hover animations
	Hand_Update_Hover_Secondary(x_secondary, mouse_x, mouse_y);
	Hand_Animate_Secondary(dt);


	// check whether a card is being held and over the discard area
	// if both checks returns true, bool over_discard return true
	bool over_discard = (held_secondary != -1) && card_selection(secondarydiscard.x, secondarydiscard.y, discard_x, discard_y, mouse_x, mouse_y);

	// card removal
	if (over_discard && CP_Input_MouseReleased(MOUSE_BUTTON_LEFT)) { // 
		blackjackAddCoin(1); // give the user a coin when card is removed
		Remove_Card(secondaryhand, &current_handsize_secondary, held_secondary); // removal of card from hand
		held_secondary = -1; // reset held and hovered values
		hovered_secondary = -1;
		over_discard = false; // reset discard hover check
		Discard_Anim_Reset(); // reset discard animation
	}
	if (held_secondary != -1) {
		Discard_Anim_Update(over_discard); // call for discard animation update if discard check is true
	}
	else {
		Discard_Anim_Reset(); // basically dont call for discard animation at all if discard check is false
	}


	// click and drag cards
	Mouse_Grab_Secondary();


	// draw card image onto mouse
	if (held_secondary != -1 && !over_discard) {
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
			Discard_Anim(mouse_x, mouse_y, secondaryhand[held_secondary]); // discard anim is used to draw the held card at the mouse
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
	}
	if (hovered_secondary != -1 && hovered_secondary != held_secondary) { // draw a card that is hovered upon
		CP_Image_Draw(secondaryhand[hovered_secondary].image, x_secondary[hovered_secondary], card_ymovement_secondary[hovered_secondary], cardwidth, cardheight, 255);
		if (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) { // enlarge and view card
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
			CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height); // translucent black background
			CP_Image_Draw(secondaryhand[hovered_secondary].image, width / 2.0f, height / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
		}
	}
	if (over_discard && held_secondary != -1) { // if card is grabbed and within discard zone
		Discard_Anim(mouse_x, mouse_y, secondaryhand[held_secondary]); // call function discard animation
	}
	Draw_Anim();
}


void card_logic_exit(void)
{
	//Clear the animation queue first so it cannot draw a card image after that image has been freed
	Reset_Draw(); //Stop using card images before freeing them
	//Discard the temporary owner and card , the next game will create fresh reward state
	drawingPlayer = -1;
	drawingCard = {};
	for (int i = 0; i < deck_size; i++) {
		CP_Image_Free(deck[i].image);
	}
	CP_Image_Free(back);

	CP_Image_Free(bgCardBorder);
}
