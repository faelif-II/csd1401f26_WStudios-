#include <stdio.h>
#include <cprocessing.h>
#include <math.h>
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Utils/utils.h"


float movement = 0.0f;

typedef struct AnimationQueue
{
	float fromX;
	float fromY;
	float toX;
	float toY;
	Card drawCard;
	int exist = 0;
};


static float fly_x, fly_y; // X and Y movement for drawn card
int animation_stage = 0; // animation counter
float cardwidth_change = cardwidth; // width and height movement for drawn card
float cardheight_change = cardheight; // used for flip and hover effect
AnimationQueue queue[20];

//Clear the ability card animation when it finishes , the turn changes or a new game starts
void Reset_Draw()
{
	//The shared queue has 20 positions , {} clears each request and sets its exist value back to 0
	//Clearing every request prevents an old ability card animation from appearing on a later turn
	for (int i = 0; i < 20; ++i) queue[i] = {};
	//Stage 0 is the start of an ability draw , the card travelling from the bottom towards the middle
	animation_stage = 0;
	//0 means no distance travelled yet , a new request must start at its starting position
	movement = 0.0f;
	//Restore the normal width and height defined in cardlogic.h , remove any leftover flip or hover size
	cardwidth_change = cardwidth;
	cardheight_change = cardheight;
	//Clear the old screen position , Drawing_Anim calculates the next card's position from its new request
	fly_x = 0.0f;
	fly_y = 0.0f;
	//Clear the finished signal so Card Logic cannot add the same reward a second time
	animation_finish = 0;
}


void Add_To_Queue(AnimationQueue anim)
{
	for (int i = 0; i < 20; ++i) {
		if (queue[i].exist == 0) {
			queue[i] = anim;
			queue[i].exist = 1;
			break;
		}
	}
}


int Check_If_In_Queue()
{
	for (int i = 0; i < 20; ++i) {
		if (queue[i].exist) {
			return 1;
		}
	}
	return 0;
}


void Start_Draw(int* handsize, float target_x, float target_y, Card drawn)
{
	float width = CP_System_GetWindowWidth();
	float height = CP_System_GetWindowHeight();
	AnimationQueue animation;

	if (*handsize != max_handsize) {
		animation.fromX = width / 2.0f;
		animation.fromY = height;
		animation.toX = target_x;
		animation.toY = target_y;
		animation.drawCard = drawn;
		cardwidth_change = cardwidth;
		cardheight_change = cardheight;
		Add_To_Queue(animation);
	}
}


void Update_Queue()
{
	for (int i = 0; i < 20 - 1; ++i) {
		queue[i] = queue[i + 1];
	}
}


int Drawing_Anim(float fromX, float fromY, float toX, float toY, Card drawncard)
{
	float width = CP_System_GetWindowWidth();
	float height = CP_System_GetWindowHeight();
	float dt = CP_System_GetDt();

	float movespeed = 2.0f * dt; // movement speed of card
	float flipspeed = 500.0f * dt; // flipping speed of card
	float increase = 10.0f * dt; // hover expand speed

	float to_target_x = 0.0f;
	float to_target_y = 0.0f;

	float from_target_x = 0.0f;
	float from_target_y = 0.0f;

	if (animation_stage == 1) { // step 1 is the back card flipping over
		cardwidth_change -= flipspeed;
		if (cardwidth_change <= 0.0f) {
			cardwidth_change = 0.0f; // limit the back card
			animation_stage = 2; // transition to step 2
		}
	}

	if (animation_stage == 2) { // step 2 is the front card freezing in center of screen
		if (cardwidth_change < cardwidth) { // expands the front card until it is the standard size
			cardwidth_change += flipspeed;
			if (cardwidth_change >= cardwidth) {
				cardwidth_change = cardwidth; // limit the front card
			}
		}
		else { // once front card is standard size, freezes it in place
			float target_w = cardwidth;
			float target_h = cardheight;

			if (card_selection(width / 2.0f, height / 2.5f, cardwidth_change, cardheight_change, CP_Input_GetMouseX(), CP_Input_GetMouseY())) { // hover effect
				target_w = 400.0f;
				target_h = 560.0f;
			}
			cardwidth_change += (target_w - cardwidth_change) * increase;
			cardheight_change += (target_h - cardheight_change) * increase;

			if (cardwidth_change > 400.0f) cardwidth_change = 400.0f; // limit how big the card can become
			if (cardwidth_change < cardwidth)  cardwidth_change = cardwidth;
			if (cardheight_change > 560.0f) cardheight_change = 560.0f;
			if (cardheight_change < cardheight) cardheight_change = cardheight;

			if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) { // click on the card to add it to hand
				animation_stage = 3; // transition to step 3
			}
		}
	}

	if (animation_stage == 0) { // step 0 is the initial drawing of back card from bottom of screen to middle
		to_target_x = width / 2.0f;
		to_target_y = height * 0.4f;
		from_target_x = fromX;
		from_target_y = fromY;
	}

	if (animation_stage == 3) { // step 3 is the front card moving from center of screen to hand
		from_target_x = width / 2.0f;
		from_target_y = height * 0.4f;
		to_target_x = toX;
		to_target_y = toY;
		cardwidth_change += (cardwidth - cardwidth_change) * increase;
		cardheight_change += (cardheight - cardheight_change) * increase;
	}


	if (movement >= 1.0f) { // hard define desired X, Y, width, and height once card is close enough to hand
		if (animation_stage == 0) { // starts the animation
			animation_stage = 1;
			movement = 0.0f;
			return 0;
		}
		if (animation_stage == 3) {
			Update_Queue();
			animation_stage = 0;
			movement = 0.0f;
			return 1;
		}
	}

	if (animation_stage == 0 || animation_stage == 3) { // store the X Y movement of the card as it transitions between stages
		movement += movespeed;
		fly_x = CP_Math_LerpFloat(from_target_x, to_target_x, movement);
		fly_y = CP_Math_LerpFloat(from_target_y, to_target_y, movement);
	}

	// drawing of card based on animation stage
	if (animation_stage == 0) CP_Image_Draw(back, fly_x, fly_y, cardwidth, cardheight, 255);
	if (animation_stage == 1) CP_Image_Draw(back, width / 2.0f, height * 0.4f, cardwidth_change, cardheight, 255);
	if (animation_stage == 2) CP_Image_Draw(drawncard.image, width / 2.0f, height * 0.4f, cardwidth_change, cardheight_change, 255);
	if (animation_stage == 3) CP_Image_Draw(drawncard.image, fly_x, fly_y, cardwidth_change, cardheight_change, 255);

	return 0;
}


void Update_Draw()
{
	//The brackets call the function , its answer is 1 if an animation is waiting and 0 if the queue is empty
	if (Check_If_In_Queue()) {
		//Only the first request plays , Drawing_Anim returns 1 when it reaches the hand and 0 while still moving
		//Card Logic reads this finished signal on the next update and adds the saved card to its saved owner's hand
		if (queue[0].exist) animation_finish = Drawing_Anim(queue[0].fromX, queue[0].fromY, queue[0].toX, queue[0].toY, queue[0].drawCard);
	}
}
