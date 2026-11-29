//---------------------------------------------------------
// file:    main.cpp
// author:  Richard
// email:   marzanrichardpaul.p@digipen.edu
//
// brief:   The root file that contains main(). Run the splashScreen
//          which runs the rest of the game.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "SplashScreen/SplashScreen.h"
#include "MainMenu/mainmenu.h"
#include <stdlib.h>

int main(void)
{
    CP_System_SetWindowSize(1600, 900);
    
    CP_Engine_SetNextGameState(splash_screen_init, splash_screen_update, splash_screen_exit);
    CP_Engine_Run(0);
    return 0;
}
