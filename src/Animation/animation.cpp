#include <stdio.h>
#include <cprocessing.h>
#include <math.h>
#include <stdbool.h>
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Utils/utils.h"


float movement = 0.0f; // movement speed of card;
int animation_finish = 1;

static float discard_timer = 0.0f; // timer that controls the rocking of the card
static float discard_scale = 1.0f; // card size multiplier, 1.0 is normal size, shrinking is adjustable

// give each card an animation sequence
typedef struct AnimationQueue
{
	float fromX; // origin x point
	float fromY; // origin y point
	float toX; // landing x point
	float toY; // landing y point
	Card drawCard; // card type/ID
	int exist = 0; // whether drawing anim is in effect
};


static float fly_x, fly_y; // X and Y movement for drawn card
int animation_stage = 0; // animation sequence counter
float cardwidth_change = cardwidth; // width and height movement for drawn card
float cardheight_change = cardheight;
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


// queue up cards to be drawn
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


// pre initialisation of drawing animation requirements
void Start_Draw(int* handsize, float target_x, float target_y, Card drawn)
{
	float width = CP_System_GetWindowWidth();
	float height = CP_System_GetWindowHeight();
	AnimationQueue animation;

	if (*handsize != max_handsize) {
		animation.fromX = width / 2.0f; // draw originates from middle bottom of screen
		animation.fromY = height;
		animation.toX = target_x; // first point that card is moved to
		animation.toY = target_y;
		animation.drawCard = drawn;
		cardwidth_change = cardwidth;
		cardheight_change = cardheight;
		Add_To_Queue(animation);
		if (queue[0].exist && queue[1].exist == 0) {
			fly_x = queue[0].fromX;
			fly_y = queue[0].fromY;
		}
	}
}


void Update_Queue()
{
	for (int i = 0; i < 20 - 1; ++i) {
		queue[i] = queue[i + 1];
	}
	queue[20 - 1].exist = 0;
}


// checks whether card has arrived in the hand area
int Card_Arriving()
{
	return queue[0].exist && animation_stage == 3;
}



// easing in and out animation
// starts slow, picks up speed in the middle, then slows down again as it reaches the end
float Ease_In_Out(float time)
{
	return time * time * (3.0f - 2.0f * time);
}


int Drawing_Anim(float fromX, float fromY, float toX, float toY, Card drawncard, Card* landed)
{
	float width = CP_System_GetWindowWidth();
	float height = CP_System_GetWindowHeight();
	float dt = CP_System_GetDt();

	float movespeed = 0.75f * dt; // movement speed of card
	float flipspeed = 500.0f * dt; // flipping speed of card
	float increase = 10.0f * dt; // hover expand speed

	float to_target_x = 0.0f; // final target position
	float to_target_y = 0.0f;

	float from_target_x = 0.0f; // initial origin position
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
				cardwidth_change = cardwidth; // limit the card width so it doesnt exceed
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

			if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) && 
				card_selection(width / 2.0f, height / 2.5f, cardwidth_change, cardheight_change, CP_Input_GetMouseX(), CP_Input_GetMouseY())) { // click on the card to add it to hand
				animation_stage = 3; // transition to step 3
				movement = 0.0f;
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


	if (animation_stage == 0 || animation_stage == 3) {
		movement += movespeed;
		if (movement > 1.0f) movement = 1.0f;

		float eased = Ease_In_Out(movement);

		fly_x = CP_Math_LerpFloat(from_target_x, to_target_x, eased);
		fly_y = CP_Math_LerpFloat(from_target_y, to_target_y, eased);

		if (movement >= 1.0f) {
			movement = 0.0f;
			if (animation_stage == 0) {
				animation_stage = 1;
				return 0;
			}
			*landed = drawncard;
			Update_Queue();
			animation_stage = 0;
			cardwidth_change = cardwidth;
			cardheight_change = cardheight;
			if (queue[0].exist) {
				fly_x = queue[0].fromX;
				fly_y = queue[0].fromY;
			}
			return 1;
		}
	}
	return 0;
}


// check for number of cards in queue to be drawn
int Cards_In_Queue()
{
	int n = 0;
	for (int i = 0; i < 20; ++i) {
		if (queue[i].exist) ++n;
	}
	return n;
}


// checks whether the card has landed in the user hand yet
int Update_Draw(Card* landed)
{
	if (queue[0].exist) { // checks whether there is a card being drawn atm
		return Drawing_Anim(queue[0].fromX, queue[0].fromY, queue[0].toX, queue[0].toY, queue[0].drawCard, landed); // when card has landed in hand return 1
	}
	return 0; // if no card is being drawn it does nothing
}


// drawing of image onto screen based on animation stage
void Draw_Anim()
{
	if (!queue[0].exist) return;

	float width = CP_System_GetWindowWidth();
	float height = CP_System_GetWindowHeight();
	Card drawncard = queue[0].drawCard;

	if (animation_stage == 0) CP_Image_Draw(back, fly_x, fly_y, cardwidth, cardheight, 255);
	if (animation_stage == 1) CP_Image_Draw(back, width / 2.0f, height * 0.4f, cardwidth_change, cardheight, 255);
	if (animation_stage == 2) CP_Image_Draw(drawncard.image, width / 2.0f, height * 0.4f, cardwidth_change, cardheight_change, 255);
	if (animation_stage == 3) CP_Image_Draw(drawncard.image, fly_x, fly_y, cardwidth_change, cardheight_change, 255);
}


// if check inZone is true, given by cardlogic.cpp
void Discard_Anim_Update(bool inZone) // if inZone is true means user mouse holding card is within discard zone
{
	float dt = CP_System_GetDt();
	float target = inZone ? 0.6f : 1.0f; // size transformation, left desired size : right original size outside zone
	float timing = CP_Math_ClampFloat(12.0f * dt, 0.0f, 1.0f); // scaling timing
	discard_scale = CP_Math_LerpFloat(discard_scale, target, timing); // scaling of based on original size and target size

	if (inZone) discard_timer += dt; // card rotation timer that runs when within discard zone
}


void Discard_Anim(float cardX, float cardY, Card heldcard)
{
	float strength = (1.0f - discard_scale) / 0.4f; // strength of card rotation based on scale

	float angle = sinf(discard_timer * 4.0f) * 10.0f * strength; // card rotation from left to right

	// drawing of card within discard zone
	CP_Image_DrawAdvanced(heldcard.image, cardX, cardY, cardwidth * discard_scale, cardheight * discard_scale, 255, angle);
}

void Discard_Anim_Reset(void) // reset values
{
	discard_timer = 0.0f;
	discard_scale = 1.0f;
}
