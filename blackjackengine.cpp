#include "cprocessing.h"
#include "blackjackengine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>




static bool blackjackActive = false;
static BLACKJACK_RESULT blackjackResult = BLACKJACK_ACTIVE;

void blackjackStart(int chessTurn)
{
    blackjackActive = true;
    blackjackResult = BLACKJACK_ACTIVE;
}

void blackjackUpdate(void)
{
    // Add Blackjack controls here.
    // When the game finishes:
    // blackjackActive = false;
}

void blackjackDraw(void)
{
    float windowWidth = (float)CP_System_GetWindowWidth();
    float windowHeight = (float)CP_System_GetWindowHeight();

    float popupWidth = windowWidth * 0.5f;
    float popupHeight = windowHeight * 0.5f;

    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(180, 180, 180, 255));

    CP_Graphics_DrawRect(
        windowWidth / 2.0f,
        windowHeight / 2.0f,
        popupWidth,
        popupHeight
    );
}
bool blackjackIsActive(void)
{
    return blackjackActive;
}

BLACKJACK_RESULT blackjackGetResult(void)
{
    return blackjackResult;
}