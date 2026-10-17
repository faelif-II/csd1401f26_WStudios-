#include "cprocessing.h"
#include "cardlogic.h"
#include "cardlogic_util.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

#define deck_size 5 // total deck size, number of cards present
#define initial_handsize 3 // starting hand size
#define max_handsize 5 // maximum hand size
#define cardwidth 180.0f // standard card size is 635 x 889
#define cardheight 252.0f // 180 x 252 is equivilant ratio

CP_Vector userhand; // define the area of where the user will hold their cards
float hand_width = 940.0f; // users hand width and height
float hand_height = 252.0f;

// colours to be used
CP_Color clear;

int width, height; // window width and height
float hand_movement = 500.0f; // how fast the hand moves up and down
float card_ymovement[max_handsize]; // individual card movement based on hover
float card_gap = -30.0f; // dist between each card in the hand
int held = -1; // define what card is being held, -1 means no card, 0 1 2 etc means have card


typedef struct // create type named "card", need to have an image and associated name
{
	CP_Image image;
	const char* name;
} Card;


Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)


static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"../../Assets/Cards/rook.png",
	"../../Assets/Cards/placeholder1.png",
	"../../Assets/Cards/placeholder2.png",
	"../../Assets/Cards/placeholder3.png",
	"../../Assets/Cards/placeholder4.png"
};
static const char* card_names[deck_size] = { "rook", "placeholder1", "placeholder2", "placeholder3", "placeholder4"}; // list of card names to be given


void shuffle_deck(void) // fisher-yates shuffle, i had to ask claude
{
	for (int i = deck_size - 1; i > 0; i--) {
		int j = CP_Random_RangeInt(0, i);
		Card temp = deck[i];
		deck[i] = deck[j];
		deck[j] = temp;
	}
}


void card_logic_init(void)
{
	// necessary stuff
	width = CP_System_GetWindowWidth();
	height = CP_System_GetWindowHeight();
	CP_Settings_RectMode(CP_POSITION_CENTER);


	// colours
	clear = CP_Color_Create(255, 255, 255, 255);

	// everything else
	userhand = CP_Vector_Set(width * 0.75f, height);
	
	// loading up all images and naming each of them
	for (int i = 0; i < deck_size; i++) {
		deck[i].image = CP_Image_Load(card_files[i]); // assign a image to the selected deck slot, starts from deck 0 to wtv
		deck[i].name = card_names[i]; // assign a name to the selected deck slot
		if (deck[i].image == NULL) { // troubleshoot if image does not load
			printf("failed to load %s\n", card_files[i]);
		}
	}

	for (int i = 0; i < max_handsize; i++) { // assign height to each indiv card
		card_ymovement[i] = height;
	}
	
	shuffle_deck(); // shuffle deck once

}


void card_logic_update(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(100, 100, 100, 255));
	float dt = CP_System_GetDt(); // delta time

	float mouse_x = CP_Input_GetMouseX(); // mouse x location
	float mouse_y = CP_Input_GetMouseY(); // mouse y location

	CP_Graphics_DrawRect(userhand.x, userhand.y, 500, 200); // testing rect cos i keep losing the area


	// draw cards into hand
	float row_width = (initial_handsize * cardwidth) + ((initial_handsize - 1) * card_gap); // calculate how wide row is based on number of cards in hand
	float first_card = (userhand.x - (row_width / 2.0f)) + (cardwidth / 2.0f); // calculate where first card will be placed
	float x[max_handsize]; // store each cards x y position
	float y[max_handsize];
	
	// calculate where each card is supposed to be in initial draw
	for (int i = 0; i < initial_handsize; i++) {
		x[i] = first_card + (i * (cardwidth + card_gap)); // x axis placement for each card

		// card movement animation, go up and down based on hover
		if (hand_hover(x[i], card_ymovement[i], cardwidth, cardheight, mouse_x, mouse_y)) {
			if (card_ymovement[i] >= height - cardheight / 2.0f) {
				card_ymovement[i] -= hand_movement * dt; // adjust y axis placement for specific card that is hovered
				if (card_ymovement[i] < height - cardheight / 2.0f) {
					card_ymovement[i] = height - cardheight / 2.0f; // restrict the y axis
				}
			}
		}
		else {
			if (card_ymovement[i] <= height) {
				card_ymovement[i] += hand_movement * dt; // reset y axis for specific card
				if (card_ymovement[i] > height) {
					card_ymovement[i] = height; // restrict the y axis
				}
			}
		}
	}

	// pick up the card that mouse clicked on
	if (held == -1 && CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		for (int i = initial_handsize - 1; i >= 0; i--) {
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

	// draw the card images to hand
	for (int i = 0; i < initial_handsize; i++) {
		if (i != held) {
			CP_Image_Draw(deck[i].image, x[i], card_ymovement[i], cardwidth, cardheight, 255);
		}
	}

	// draw card image onto mouse
	if (held != -1) {
		CP_Image_Draw(deck[held].image, mouse_x, mouse_y, cardwidth, cardheight, 255);
	}
	
	// need implement a card play area
	// need implement drawing cards
	// need implement updating handsize when playing/drawing cards

	if (CP_Input_KeyTriggered(KEY_Q)) { // temporary quit key
		CP_Engine_Terminate();
	}
}

void card_logic_exit(void)
{
	for (int i = 0; i < deck_size; i++) {
		CP_Image_Free(deck[i].image);
	}
}
