#include "cprocessing.h"
#include "SplashScreen/SplashScreen.h"
#include "MainMenu/mainmenu.h"
//#define _CRTDBG_MAP_ALLOC
#include <stdlib.h>
//#include <crtdbg.h>

int main(void)
{
    //_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    CP_System_SetWindowSize(1600, 900);

    
    CP_Engine_SetNextGameState(splash_screen_init, splash_screen_update, splash_screen_exit);
    CP_Engine_Run(0);
    return 0;
}
