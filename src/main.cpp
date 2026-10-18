#include "cprocessing.h"
#include "MainMenu/mainmenu.h"

int main(void)
{
    
    CP_System_SetWindowSize(1920, 1080);

    
    CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
    CP_Engine_Run(0);
    return 0;
}
