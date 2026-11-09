#include "cprocessing.h"
#include "SplashScreen/SplashScreen.h"
#include "MainMenu/mainmenu.h"

int main(void)
{
    
    // CP_System_SetWindowSize(1920, 1080);
    CP_System_SetWindowSize(1600, 900);

    
    CP_Engine_SetNextGameState(splash_screen_init, splash_screen_update, splash_screen_exit);
    CP_Engine_Run(0);
    return 0;
}
