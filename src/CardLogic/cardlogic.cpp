#include <stdio.h>
#include <math.h>
#include "cprocessing.h"
#include "cardlogic.h"
#include "cardlogic_util.h"

#define deck_size 5 // total deck size, number of cards present
#define cardwidth 200.0f // standard card size is 635 x 889
#define cardheight 280.0f // 200 x 280 is equivilant ratio

CP_Vector userhand; // define the area of where the user will hold their cards
CP_Color clear;

int width, height;

typedef struct // create type named "card", need to have an image and associated name
{
	CP_Image image;
	const char* name;
} Card;

Card deck[deck_size]; // defines array deck as type "card", it contains values up to the number of cards to be input (defined by deck_size)

static const char* card_files[deck_size] = { // list of card locations, to be called upon
	"../Assets/Cards/rook.png",
	"../Assets/Cards/placeholder1.png",
	"../Assets/Cards/placeholder2.png",
	"../Assets/Cards/placeholder3.png",
	"../Assets/Cards/placeholder4.png"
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
	userhand = CP_Vector_Set(width / 2, height);
	
	// loading up all images and naming each of them
	for (int i = 0; i < deck_size; i++) {
		deck[i].image = CP_Image_Load(card_files[i]); // assign a image to the selected deck slot, starts from deck 0 to wtv
		deck[i].name = card_names[i]; // assign a name to the selected deck slot
	}
	
	shuffle_deck(); // call shuffle deck once

}

void card_logic_update(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(100, 100, 100, 255));

	float hand_hover_movement(600.0f, 200.0f, width, height, CP_Input_GetMouseX(), CP_Input_GetMouseY());

	CP_Settings_Fill(clear);
	CP_Graphics_DrawRect(userhand.x, userhand.y, 600.0f, 200.0f);
}

void card_logic_exit(void)
{
	for (int i = 0; i < deck_size; i++) {
		CP_Image_Free(deck[i].image);
	}
}
