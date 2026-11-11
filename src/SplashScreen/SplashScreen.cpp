#include  "cprocessing.h"
#include "../MainMenu/mainmenu.h"

/*
0 sec: start of programme
0 - 0.6 sec: digipen image fully fades in
0.6 - 1.9 sec: digipen image remains on screen
1.9 - 2.5 sec: digipen image fades out
2.5 - 3.1 sec: our team logo fades in
3.1 - 4.4 sec: our logo remains on screen
4.4 - 5 sec: our logo fades out
*/

#define duration 2.5f // 2.5sec for each image, 5sec duration total
#define fade 0.6f // from start fade in fully at 0.6sec and fade out fully at 0.6sec from end of anim
#define logocount 2 // image count that will be cycled through

static float timer; // start time
static int picture; // picture counter, starts from 0 to etc
static CP_Image logos[logocount]; // array of images


void splash_screen_init(void)
{
	// images stored in an array
	logos[0] = CP_Image_Load("../../Assets/DigiPen_Singapore_WEB_WHITE.png");
	logos[1] = CP_Image_Load("../../Assets/DigiPen_Singapore_WEB_WHITE.png"); // add in our team logo here

	timer = 0.0f; // reset timer to 0 every init
	picture = 0; // track which image to load
}


void splash_screen_update(void)
{
	int width = CP_System_GetWindowWidth();
	int height = CP_System_GetWindowHeight();
	float dt = CP_System_GetDt();

	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_ClearBackground(CP_Color_Create(0, 0, 0, 255));
	
	float opacity = 255.0f; // opacity of the image

	timer += dt; // opacity transition timer

	if (timer < fade) { // if timer is below 0.6sec image is still in fade in phase
		opacity = 255.0f * (timer / fade); // fade in of the image
	}
	else if (timer > duration - fade) { // if timer is 0.6sec before the ending fade out phase
		opacity = 255.0f * ((duration - timer) / fade); // fade out the image
	}

	if (opacity < 0.0f) opacity = 0.0f; // clamp values for opacity
	if (opacity > 255.0f) opacity = 255.0f;

	CP_Image_Draw(logos[picture], width / 2.0f, height / 2.0f, width, height, (int)opacity); // drawing of image onto screen

	if (timer >= duration || CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) { // after 5 seconds
		timer = 0.0f; // reset timer
		++picture; // go to next image
		if (picture >= logocount) { // go to main menu once all images cycled through
			CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
		}
	}
}


void splash_screen_exit(void)
{
	for (int i = 0; i < logocount; i++) { // free all images in the array
		CP_Image_Free(logos[i]);
	}
}
