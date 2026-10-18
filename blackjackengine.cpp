#include "blackjackengine.h"
#include "cprocessing.h"
#include <stdio.h>
#include <cstdlib>
#include <ctime>

// Boolean value that will be true if blackjack is active
static bool blackjackActive = false;

//  Scores for the player and dealer.
static int playerTotal = 0;
static int dealerTotal = 0;

// Boolean value that will be true if blackjack dropdown panel is active
static bool blackjackPanelOpen = false;

// Arrays values for hand size 
//Set both max hands at 5 cards
static int playerCards[5];
static int dealerCards[5];
static int playerCardCount = 0;
static int dealerCardCount = 0;

// Stores the result after the round ends.
static BLACKJACK_RESULT blackjackResult = BLACKJACK_ACTIVE;

// Boolean value that will be true if blackjack is finished panel.
static bool blackjackFinished = true;

// Every turn player get 1 coin, Start with 1
static int player1coins = 1;
int player2coins = 1;

// Compares the final scores and stores the winning result.
static void FinishRound(void)
{
    if (dealerTotal > 21 || playerTotal > dealerTotal)
        blackjackResult = BLACKJACK_PLAYER_WIN;
    else if (playerTotal < dealerTotal)
        blackjackResult = BLACKJACK_DEALER_WIN;
    else
        blackjackResult = BLACKJACK_DRAW;

    blackjackFinished = true;
}

int DrawCard()
{
    //Function to draw a random card
    return (rand() % 10) + 1;
}

void blackjackStart(int isThereExtraPlayer)
{
    // Cannot begin blackjack if no coins
    if ((isThereExtraPlayer ? (player1coins <= 0) : (player2coins <= 0 )) || blackjackFinished == false)
        return;

    // Different seed for random number based on time
    srand((unsigned int)time(NULL));

    // Starting a round costs one coin.
    isThereExtraPlayer ? player1coins-- : player2coins--;

    // Reset the state from the previous round.
    blackjackActive = true;
    blackjackResult = BLACKJACK_ACTIVE;
    blackjackFinished = false;

    // Each side draw 2
    playerCardCount = 2;
    dealerCardCount = 2;

    playerCards[0] = DrawCard(); playerCards[1] = DrawCard();

    // Dealer currently set to 14 for its hand
    dealerCards[0] = 7;
    dealerCards[1] = 7;

    // Calculate the total score for the dealer and the player
    playerTotal = playerCards[0] + playerCards[1];
    dealerTotal = dealerCards[0] + dealerCards[1];

    // Side panel will open when round begins 
    //blackjackPanelOpen = true;
}

void blackjackUpdate(int isThereExtraPlayer, bool *isBlackjackPanelOpen)
{
    // Retrieve the current window size and the mouse position
    float width = isThereExtraPlayer ? 500.0f : CP_System_GetWindowWidth();
    float height = isThereExtraPlayer ? 500.0f : CP_System_GetWindowHeight();
    float mouseX = CP_Input_GetMouseX();
    float mouseY = CP_Input_GetMouseY();

    // Clicking it calls the function that will either close the blackjack panel or open it
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) && mouseX >= width - 140.0f && mouseX <= width - 20.0f && mouseY >= 20.0f && mouseY <= 70.0f)
            *isBlackjackPanelOpen = !*isBlackjackPanelOpen;


    //If either blackjack is not active or the panel is not open nothing happen
    if (!*isBlackjackPanelOpen)
        return;

    // Buttons will be near the bottom of the screen
    float buttonY = CP_System_GetWindowHeight() - 70.0f;

    // Only when round ends blackjack is finished 
    if (blackjackFinished)
    {
        // Try again
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) &&
            mouseX >= width - 260.0f && mouseX <= width - 120.0f &&
            mouseY >= buttonY - 25.0f && mouseY <= buttonY + 25.0f)
        {
            blackjackStart(isThereExtraPlayer);
        }

        return;
    }

    // If player press the hit button he will draw another card and then it will calculate who wins 
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) &&
        mouseX >= width - 330.0f && mouseX <= width - 190.0f &&
        mouseY >= buttonY - 25.0f && mouseY <= buttonY + 25.0f)
    {
        blackjackHit();
    }

    // If he press stand button he will do nothing and it will go to calculate who wins
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) &&
        mouseX >= width - 180.0f && mouseX <= width - 40.0f &&
        mouseY >= buttonY - 25.0f && mouseY <= buttonY + 25.0f)
    {
        blackjackStand();
    }
}

void blackjackDraw(int isThereExtraPlayer, bool *isBlackjackPanelOpen)
{
    // Retrieve the current window dimensions
    float width = isThereExtraPlayer ? 500.0f : CP_System_GetWindowWidth();
    float height = isThereExtraPlayer ? 500.0f : CP_System_GetWindowHeight();
    


    // Create the small blackjack tab at the top right
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(150, 170, 190, 255));
    CP_Graphics_DrawRect(width - 80.0f, 45.0f, 120.0f, 50.0f);
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(18.0f);
    CP_Font_DrawText("BLACKJACK", width - 80.0f, 45.0f);

    //If blackjack panel is not open function ends here 
    if (!*isBlackjackPanelOpen) return;

    


    // Create big blackjack tab 
    CP_Settings_RectMode(CP_POSITION_CORNER);
    CP_Settings_Fill(CP_Color_Create(190, 200, 210, 255));
    CP_Graphics_DrawRect(width - 360.0f, 75.0f, 340.0f, CP_System_GetWindowHeight() - 95.0f);
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(22.0f);
    CP_Font_DrawText("OPPONENT CARDS", width - 190.0f, 120.0f);
    CP_Font_DrawText("YOUR CARDS", width - 190.0f, 390.0f);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));


    // Create dealer and player card as two white rectangles , using a for loop that counts the amount of cards that they have 
    //Each subsequent card will have a gap of 10 but will have a x coord differnce of 60  
    for (int i = 0; i < dealerCardCount; i++) CP_Graphics_DrawRect(width - 300.0f + (i * 60.0f), 200.0f, 50.0f, 80.0f);
    for (int i = 0; i < playerCardCount; i++) CP_Graphics_DrawRect(width - 300.0f + (i * 60.0f), 470.0f, 50.0f, 80.0f);
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(24.0f);
    // Temporary text storage used before drawing words or numbers on screen.
    char text[32];

   
    //sprintf_s works by specifying which array it will store the string in , what is the size of the array , what is the format , and the value to be stored
    for (int i = 0; i < dealerCardCount; i++) { sprintf_s(text, 32, "%d", dealerCards[i]); CP_Font_DrawText(text, width - 300.0f + i * 60.0f, 200.0f); }

    // same array is also used for player card value
    for (int i = 0; i < playerCardCount; i++) { sprintf_s(text, 32, "%d", playerCards[i]); CP_Font_DrawText(text, width - 300.0f + i * 60.0f, 470.0f); }

    // Print your score and the dealer score 
    sprintf_s(text, 32, "You: %d  Dealer: %d", playerTotal, dealerTotal);
    CP_Font_DrawText(text, width - 190.0f, 600.0f);

    // Print the number of coins you have
    sprintf_s(text, 32, "COINS: %d", isThereExtraPlayer ? player1coins : player2coins);
    CP_Font_DrawText(text, width - 190.0f, 630.0f);

    // If blackjack is finished
    if (blackjackFinished)
    {
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Settings_TextSize(30.0f);

        //Show the results 
        if (blackjackResult == BLACKJACK_PLAYER_WIN)
            CP_Font_DrawText("YOU WIN", width - 190.0f, CP_System_GetWindowHeight() - 120.0f);
        else if (blackjackResult == BLACKJACK_DEALER_WIN)
            CP_Font_DrawText("YOU LOSE", width - 190.0f, CP_System_GetWindowHeight() - 120.0f);
        else
            CP_Font_DrawText("DRAW", width - 190.0f, CP_System_GetWindowHeight() - 120.0f);

        CP_Settings_Fill(CP_Color_Create(70, 100, 170, 255));
        CP_Graphics_DrawRect(width - 190.0f, CP_System_GetWindowHeight() - 70.0f, 140.0f, 50.0f);

        //Show play again 
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Settings_TextSize(18.0f);
        CP_Font_DrawText("PLAY AGAIN", width - 190.0f, CP_System_GetWindowHeight() - 70.0f);
    }

    // If blackjack not finished , show hit and stand 
    else
    {
        CP_Settings_Fill(CP_Color_Create(70, 150, 70, 255));
        CP_Graphics_DrawRect(width - 260.0f, CP_System_GetWindowHeight() - 70.0f, 140.0f, 50.0f);
        CP_Settings_Fill(CP_Color_Create(170, 70, 70, 255));
        CP_Graphics_DrawRect(width - 110.0f, CP_System_GetWindowHeight() - 70.0f, 140.0f, 50.0f);

        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Settings_TextSize(20.0f);
        CP_Font_DrawText("HIT", width - 260.0f, CP_System_GetWindowHeight() - 70.0f);
        CP_Font_DrawText("STAND", width - 110.0f, CP_System_GetWindowHeight() - 70.0f);
    }
}

void blackjackTogglePanel(void)
{
    // everytime the blackjackTogglePanel is called , it will invert the value
    // False > True vice versa
    blackjackPanelOpen = !blackjackPanelOpen;
}

//If functions are called , return specified values
bool blackjackIsPanelOpen(void)
{
    return blackjackPanelOpen;
}

bool blackjackIsActive(void)
{
    return blackjackActive;
}

BLACKJACK_RESULT blackjackGetResult(void)
{
    return blackjackResult;
}

int blackjackGetPlayerTotal(void)
{
    return playerTotal;
}

int blackjackGetDealerTotal(void)
{
    return dealerTotal;
}
//Add coin if blackjackAddCoin is called 
void blackjackAddCoin(int isThereExtraPlayer)
{
   isThereExtraPlayer ? player1coins++ : player2coins++;
}


//Do note when you click hit , Dealer will only draw 1 card .
void blackjackHit(void)
{
    // If blackjack is not happening nothing will happen
    if (!blackjackActive)
    {
        return;
    }

    //Prevent from hitting if player has more than 5 cards 
    if (playerCardCount >= 5)
    {
        return;
    }


    // Draw and store the new card
    int newCard = DrawCard();
    playerTotal += newCard;
    if (playerCardCount < 5) playerCards[playerCardCount++] = newCard;

    
    // If more than 21 player lose.
    if (playerTotal > 21)
    {
        blackjackResult = BLACKJACK_DEALER_WIN;
        blackjackFinished = true;
        return;
    }

    // If you hit the dealer will draw until his total is minimally 17 
    // Card hand limit set at 5 due to blackjack rules 
    if (dealerTotal < 17 && dealerCardCount < 5)
    {
        int dealerCard = DrawCard();
        dealerCards[dealerCardCount++] = dealerCard;
        dealerTotal += dealerCard;
    }

    // If dealer score is above or equal to 17 it will start comparing score as per normal blackjack rules 
    if (dealerTotal >= 17)
        FinishRound();
}

//Dealer will keep drawing until it hits the limit 
void blackjackStand(void)
{
    // If blackjack is not happening nothing will happen.
    if (!blackjackActive)
    {
        return;
    }

    // If you stand the dealer will draw until his total is minimally 17 and then it will compare the scores 
    // Card hand limit set at 5 due to blackjack rules 
    while (dealerTotal < 17 && dealerCardCount < 5)
    {
        int dealerCard = DrawCard();
        dealerCards[dealerCardCount++] = dealerCard;
        dealerTotal += dealerCard;
    }

    FinishRound();
}
