//---------------------------------------------------------
// file:    SplashScreen.cpp
// author:  Tze Han
// email:   tzehan.lim@digipen.edu
//
// brief:   Plays the initial opening credits when launching the 
//			game for the first time.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include  "cprocessing.h"
#include "../MainMenu/mainmenu.h"
#include "../SFX/sfx.h"
#include <stdio.h>
#include <math.h>

/*
0 sec: start of programme
0 - 0.6 sec: digipen image fully fades in
0.6 - 1.9 sec: digipen image remains on screen
1.9 - 2.5 sec: digipen image fades out
2.5 - 3.1 sec: our team logo fades in
2.5 - 4 sec: eye on team logo starts moving around
3.1 - 4.4 sec: our logo remains on screen
4.4 - 5 sec: our logo fades out
*/

#define duration 2.5f // 2.5sec for each image, 5sec duration total
#define fade 0.6f // from start fade in fully at 0.6sec and fade out fully at 0.6sec from end of anim
#define logocount 2 // image count that will be cycled through

#define PI 3.14159f
#define eye_x 1178.5f // location of where the eye pupil will be located
#define eye_y 487.0f
#define eye_w 25.0f // width and height of pupil
#define eye_h 126.0f
#define eye_travel 20.0f // how far it will travel from left to right
#define eye_start 0.0f // when the eye will start moving from load
#define eye_time 1.5f // how long it will move for
#define eye_cycles 1.5f // how many times the eye moves left to right
#define WStudio_picture 1

static float timer; // start time
static int picture; // picture counter, starts from 0 to etc
static CP_Image logos[logocount]; // array of images
CP_Image eye;


void splash_screen_init(void)
{
	// images stored in an array
	CP_System_SetWindowTitle("REACT || DORMIO");
	logos[0] = CP_Image_Load("Assets/DigiPen_Singapore_WEB_WHITE.png"); // digipen logo
	logos[1] = CP_Image_Load("Assets/WStudio_logo.png"); // team logo
	eye = CP_Image_Load("Assets/eye.png"); // eye pupil logo

	Init_SFX();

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

	CP_Image_Draw(logos[picture], width / 2.0f, height / 2.0f, (float)width, (float)height, (int)opacity); // drawing of image onto screen

	if (timer >= duration || CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) { // after 5 seconds
		timer = 0.0f; // reset timer
		++picture; // go to next image
		if (picture >= logocount) { // go to main menu once all images cycled through
			CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
		}
	}

	if (picture == WStudio_picture) { // drawing of the pupil for WStudio logo
		float t = timer - eye_start; // timing of when the
		float offset = 0.0f; // for the left to right movement
		if (t >= 0.0f && t < eye_time) { // runs a timer that lasts 1.5sec
			float r = (eye_cycles + 1.0f) / eye_time; // full speed, calculated in cycles per second
			float tc = (eye_cycles - 1.0f) / r; // time spent at full speed
			float phase; // keep track of cycles done

			if (t < tc) { // first two phases, steady movement
				phase = r * t;
			}
			else { // third phase, eyes slows down gradually
				float td = t - tc;
				phase = (eye_cycles - 1.0f) + r * td - 0.25f * r * r * td * td;
			}

			offset = eye_travel * sinf(2.0f * PI * phase); // calculating offset based on phase
		}

		CP_Image_Draw(eye, (eye_x + offset), eye_y, eye_w, eye_h, (int)opacity); // draw the eye pupil
	}
}


void splash_screen_exit(void)
{
	Init_BackgroundMusic();

	for (int i = 0; i < logocount; i++) { // free all images in the array
		CP_Image_Free(logos[i]);
	}
	CP_Image_Free(eye);
}
