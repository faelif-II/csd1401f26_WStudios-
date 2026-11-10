#include "blackjackengine.h"
#include "cprocessing.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include <stdio.h>
#include <cstdlib>
#include <ctime>

//Set max hand size and deck size
//Max 5 cards per hand , deck has 52 cards with 4 of each rank
static const int maxHandSize = 5;
static const int deckSize = 52;
//Dealer stops at this score or when it has 5 cards
static const int dealerStandScore = 20;
//Set how many seconds the result takes to fade
static const float resultFadeSeconds = 3.0f;

//Struct for blackjack game that has the needed variables
struct blackjackGame
{
    bool active;         //True means Blackjack is still being played
    bool panelOpen;      //True to open the tab , false to close it
    float panelMovement; //0 means closed , 1 means fully open
    //panelOpen sets open or close , panelMovement stores how far it has moved
    int coins;                    //Amount of coins this player has
    int cardLogicPlayerId;        //Set which player gets the ability card
    int playerTotal;              //Total score of the player cards
    int dealerTotal;              //Dealer total including the hidden card
    int playerCards[maxHandSize]; //Player card hand ( max 5 )
    int dealerCards[maxHandSize]; //Dealer card hand ( max 5 )
    int deck[deckSize];           //Array for the full deck
    int nextCard;                 //Array index for the next card in the deck
    int playerCardCount;          //Player card count including cards still moving
    int dealerCardCount;          //Dealer card count including cards still moving
    //Cards are stored first , visible count only goes up when they finish moving
    int playerVisibleCount;  //How many player cards finished moving
    int dealerVisibleCount;  //How many dealer cards finished moving
    bool dealerRevealed;     //True shows dealer first card , false keeps it hidden
    //Each tab has its own animations , animation.cpp runs them
    drawAnimation animation; //Store this tab's card animations and their progress
    bool roundFinished;      //True when Blackjack has finished
    bool playerLost;         //True makes player cards grey
    bool dealerLost;         //True makes dealer cards grey
    float resultTime;        //Count seconds for the result to fade
    button tab;              //Button to open or close Blackjack
    button hitButton;        //Hit button to draw another card
    button standButton;      //Stand button for dealer to finish drawing
    button playAgainButton;  //Start or Try Again button , needs at least 1 coin
};

//Two structs created for each player , primary & secondary
//Each player has their own deck , cards , coins and animations
static blackjackGame blackjackPrimary;
static blackjackGame blackjackSecondary;

//False for single player , Blackjack is on the right
static bool twoPlayerMode = false;

//Image slots for the blackjack artwork ( to include Queen , King , Jack later )
static CP_Image blackjackCardImages[11] = {};
//Same card back for the deck and hidden dealer card
static CP_Image blackjackBackImage = NULL;
//Make grey card images once when loading
static CP_Image blackjackGrayCardImages[11] = {};
//Images for the Blackjack tab and buttons
static CP_Image blackjackPanelImage = NULL;
static CP_Image blackjackTabImage = NULL;
static CP_Image blackjackDealerBorder = NULL;
static CP_Image blackjackPlayerBorder = NULL;
static CP_Image blackjackCounterImage = NULL;
static CP_Image blackjackCoinImage = NULL;
static CP_Image blackjackArrowUp = NULL;
static CP_Image blackjackArrowDown = NULL;
static CP_Image blackjackBlueButton = NULL;
static CP_Image blackjackRedButton = NULL;
static CP_Image blackjackDeckStack = NULL;
//Result use images as we are fading them with opacity 
static CP_Image blackjackWinImage = NULL;
static CP_Image blackjackLoseImage = NULL;
static CP_Image blackjackDrawImage = NULL;

//blackjackGame game gives the function a copy of the game
//Return the changed copy and save it with game = functionName(game)
//Drawing functions only read the game

//Create 4 of each rank from 1 to 13 , then shuffle the deck
//Only pass the deck array here
static void shuffleDeck(int deck[deckSize])
{
    int position = 0; //Next empty slot in the deck
    for (int copy = 0; copy < 4; copy++)
    {
        for (int rank = 1; rank <= 13; rank++)
        {
            deck[position] = rank; //Ace = 1 , Jack = 11 , Queen = 12 , King = 13
            position++;
        }
    }

    //Swap card at i with a random card from index 0 to i
    //Use i + 1 because index 0 is included , i of 51 gives 52 choices
    for (int i = deckSize - 1; i > 0; i--)
    {
        int randomPosition = rand() % (i + 1);
        int savedCard = deck[i];
        deck[i] = deck[randomPosition];
        deck[randomPosition] = savedCard;
    }
    //Swapping only changes positions , there are still 4 of each rank
}


//Calculate the score for the current hand.
static int calculateTotal(const int cards[maxHandSize], int cardCount, int firstCard)
{
    int total = 0;
    bool hasAce = false;

    //firstCard value can either be 0 or 1 . Depending if the dealer first card is flipped or not
    //If it is 1 , it will start from the second index in the array [1]
    //If it is 0, it will start from the first index in the array [0[
    for (int i = firstCard; i < cardCount; i++)
    {

        //Jack , Queen , King values are 10 in blackjack
        if (cards[i] > 10)
        {
            total += 10; 
        }
        //Any other card that is not Jack , Queen , King
        else
        {
            total += cards[i]; 
        }

        //Check if we have any card with the value 1 (1 is ace)
        if (cards[i] == 1)
        {
            hasAce = true;
        }
    }

    //Due to ace ruling , ONLY if your hand will be less or equal to 21 , then the ace will activate as 11
    //We aldy count in total ace as 1 , so we only plus 10
    if (hasAce == true && total + 10 <= 21)
    {
        total += 10;
    }
    return total;
}

//Helper function to draw Images such as the tab, coin , misc stuff
static void drawBlackjackImage(CP_Image image, float x, float y, float width, float height, int opacity)
{
   
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(image, x, y, width, height, opacity);
}

//Draw the card image , use grey if that hand lost
static void drawPlayingCard(int card, float x, float y, float cardWidth, float cardHeight, bool handLost)
{

    int imageRank = card; 
    if (imageRank > 10)
    {
        imageRank = 10; //Use the 10 image for Jack , Queen and King
    }
    CP_Image image = blackjackCardImages[imageRank];
    int opacity = 255; //255 is set to fully visible 
    if (handLost == true)
    {
        image = blackjackGrayCardImages[imageRank];
        opacity = 160; //Hand will be gray 
    }
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(image, x, y, cardWidth, cardHeight, opacity);
}

//Draw the card back for the deck or hidden dealer card
static void drawCardBack(float x, float y, float cardWidth, float cardHeight)
{
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(blackjackBackImage, x, y, cardWidth, cardHeight, 255);
}

//Struct for the positions and sizes for one Blackjack tab
struct blackjackLayout
{
    float left;         //Left side of the tab
    float top;          //Top of the tab
    float width;        //Width of the tab
    float height;       //Full tab height before opening animation
    float center;       //Middle X of the tab for cards and text
    float cardWidth;    //Card width before making it fit the hand
    float deckWidth;    //Deck width , cards start their animation at this width
    float dealerTitleY; //Y for dealer label
    float dealerCardsY; //Y for dealer cards
    float deckY;        //Y for deck and card flips
    float playerTitleY; //Y for player label
    float playerCardsY; //Y for player cards
    float coinsY;       //Y for coin text
    float resultY;      //Y for win , lose or draw text
    float buttonY;      //Y for the bottom buttons
    float buttonHeight; //Same height for all buttons
    float textScale;    //Text size scale , 1 when tab width is 429
};

//Fit Blackjack beside the board , keep the image ratio of 429 x 878
static blackjackLayout setupBlackjackLayout(bool leftSide, float boardCenterX, float squareSize)
{
    blackjackLayout layout = {};
    float margin = CP_System_GetWindowWidth() / 50.0f;
    if (margin < 10.0f)
    {
        margin = 10.0f;
    }
    float gapFromBoard = CP_System_GetWindowWidth() * 0.015f;
    if (gapFromBoard < 12.0f)
    {
        gapFromBoard = 12.0f;
    }
    if (gapFromBoard > 24.0f)
    {
        gapFromBoard = 24.0f;
    }

    //Board has 8 squares , so half the board is 4 squares
    float halfBoardWidth = 4.0f * squareSize;
    float boardLeft = boardCenterX - halfBoardWidth;
    float boardRight = boardCenterX + halfBoardWidth;
    float availableWidth;
    if (leftSide == true)
    {
        availableWidth = boardLeft - gapFromBoard - margin;
    }
    else
    {
        availableWidth = CP_System_GetWindowWidth() - margin - boardRight - gapFromBoard;
    }
    //At height 1080 , 1080 / 35 leaves 31 above and 1080 / 54 leaves 20 below
    layout.top = CP_System_GetWindowHeight() / 35.0f;
    float bottomMargin = CP_System_GetWindowHeight() / 54.0f;
    layout.height = CP_System_GetWindowHeight() - layout.top - bottomMargin;
    layout.width = layout.height * 429.0f / 878.0f;
    if (layout.width > availableWidth)
    {
        layout.width = availableWidth;
    }
    //Set a minimum width so Blackjack does not get too narrow
    float minimumWidth = 220.0f;
    if (twoPlayerMode == true)
    {
        minimumWidth = 140.0f;
    }
    if (layout.width < minimumWidth)
    {
        layout.width = minimumWidth;
    }
    //Calculate height from width so the image keeps its shape
    layout.height = layout.width * 878.0f / 429.0f;
    layout.left = CP_System_GetWindowWidth() - margin - layout.width;
    if (leftSide == true)
    {
        layout.left = margin;
    }
    layout.center = layout.left + layout.width / 2.0f;
    layout.textScale = layout.width / 429.0f;

    //Leave space for the labels and cards inside the borders
    layout.cardWidth = CP_System_GetWindowHeight() / 9.5f;
    if (layout.cardWidth > layout.height / 9.5f)
    {
        layout.cardWidth = layout.height / 9.5f;
    }
    layout.deckWidth = layout.width * 0.21f;
    //Get each Y using the tab top plus part of its height
    layout.dealerTitleY = layout.top + layout.height * 0.205f;
    layout.dealerCardsY = layout.top + layout.height * 0.31f;
    layout.deckY = layout.top + layout.height * 0.50f;
    layout.playerTitleY = layout.top + layout.height * 0.615f;
    layout.playerCardsY = layout.top + layout.height * 0.72f;
    layout.coinsY = layout.top + layout.height * 0.855f;
    layout.resultY = layout.top + layout.height / 2.0f;
    layout.buttonY = layout.top + layout.height * 0.94f;
    //Use image ratio 399 x 131 for button height
    layout.buttonHeight = layout.width * 0.42f * 131.0f / 399.0f;
    return layout;
}

//Set button positions and sizes for drawing and clicking
static blackjackGame setupBlackjackButtons(blackjackGame game, blackjackLayout layout, bool leftSide)
{
    game.tab.label = ""; //Leave text empty because the spade image is the button
    game.tab.width = layout.width * 0.28f;
    game.tab.height = game.tab.width * 90.0f / 130.0f;
    game.tab.x = layout.left + layout.width * 0.76f;
    if (leftSide == true)
    {
        game.tab.x = layout.left + layout.width * 0.24f;
    }
    game.tab.y = layout.top + game.tab.height * 0.30f;

    game.hitButton.label = "HIT";
    game.hitButton.x = layout.left + layout.width * 0.26f;
    game.hitButton.y = layout.buttonY;
    game.hitButton.width = layout.width * 0.42f;
    game.hitButton.height = layout.buttonHeight;

    game.standButton.label = "STAND";
    game.standButton.x = layout.left + layout.width * 0.74f;
    game.standButton.y = layout.buttonY;
    game.standButton.width = layout.width * 0.42f;
    game.standButton.height = layout.buttonHeight;

    
    

    //Hit & Stand will be replaced by try again if round is finished 
    if (game.roundFinished == true)
    {
        game.playAgainButton.label = "TRY AGAIN";
    }
    else {
        game.playAgainButton.label = "START BLACKJACK";
    }
    game.playAgainButton.x = layout.center;
    game.playAgainButton.y = layout.buttonY;
    game.playAgainButton.width = layout.width * 0.90f;
    game.playAgainButton.height = layout.buttonHeight;
    return game;
}


static blackjackGame finishRound(blackjackGame game)
{
    if (game.roundFinished == true)
    {
        return game; 
    }

    if (game.playerTotal > 21)
    {
        game.roundFinished = true; //Player has more than 21 , no reward
        game.playerLost = true;
    }
    else if (game.dealerTotal > 21 || game.playerTotal > game.dealerTotal)
    {
        game.roundFinished = true; //Player won , give 1 ability card
        game.dealerLost = true;
        card_logic_award_blackjack_win(game.cardLogicPlayerId);
    }
    else if (game.playerTotal < game.dealerTotal)
    {
        game.roundFinished = true; //Player lost , no reward
        game.playerLost = true;
    }
    else
    {
        game.roundFinished = true; //Same total means draw , no reward
    }

    //Set these after Blackjack finishes
    game.resultTime = 0.0f;          //Start the result fade timer at 0
    game.active = false;             //Game has finished so start it to false 
    game.dealerRevealed = true;      //Show dealer first card and full total
    return game;
}

//Set the image and hand slot for one card animation
static drawRequest makeDrawRequest(int rank, int cardIndex)
{
    drawRequest request = {}; //Start numbers at 0 and booleans at false
    request.cardIndex = cardIndex;
    int imageRank = rank;
    if (imageRank > 10)
    {
        imageRank = 10; //Use the 10 image , keep the original card rank
    }
    request.frontImage = blackjackCardImages[imageRank];
    request.backImage = blackjackBackImage;
    request.heightRatio = 1.4f; //Card height = card width x 1.4
    //abilityCard stays false for Blackjack
    //setupDraw sets the positions before the card starts moving
    return request;
}

//Queue the animation for this player card
static blackjackGame startPlayerDraw(blackjackGame game, int cardIndex)
{
    drawRequest request = makeDrawRequest(game.playerCards[cardIndex], cardIndex);
    game.animation = Start_Draw(game.animation, request);
    return game;
}

//Queue dealer card animation , hide the first card if needed
static blackjackGame startDealerDraw(blackjackGame game, int cardIndex)
{
    drawRequest request = makeDrawRequest(game.dealerCards[cardIndex], cardIndex);
    request.dealerCard = true;
    if (cardIndex == 0 && game.dealerRevealed == false)
    {
        request.hiddenCard = true;
    }
    game.animation = Start_Draw(game.animation, request);
    return game;
}

//Flip dealer first card without drawing a new card
static blackjackGame revealDealerCard(blackjackGame game)
{
    if (game.dealerRevealed == true)
    {
        return game; //Card is already shown so no need to flip it
    }

    drawRequest request = makeDrawRequest(game.dealerCards[0], 0);
    request.dealerCard = true;
    request.revealCard = true;
    game.animation = Start_Draw(game.animation, request);
    return game;
}

//Start a round for this player
static blackjackGame startRound(blackjackGame game)
{
    //Need at least 1 coin to start blackjack
    if (game.coins <= 0)
    {
        return game; 
    }
    //Wait for animations to finish 
    if (game.animation.count > 0)
    {
        return game; 
    }

    shuffleDeck(game.deck); //Shuffle the deck 
    game.nextCard = 0;      //Check the upcoming card 

    //Re intialise some of the boolean values 

    game.coins--;               //Spend one coin
    game.active = true;         //Set game to active 
    game.roundFinished = false; 
    game.playerLost = false;    //So neither player nor dealer hand will be grey
    game.dealerLost = false;

    game.resultTime = 0.0f;
    
    game.playerCardCount = 2; //Player starts with two cards
    game.dealerCardCount = 2; //Dealer starts with two cards

    //How many cards have finished their animations
    game.playerVisibleCount = 0; 
    game.dealerVisibleCount = 0;

    //So that the dealer first card will be hidden.
    game.dealerRevealed = false; 

    //Draw 2 cards for player 
    for (int i = 0; i < 2; i++)
    {
        game.playerCards[i] = game.deck[game.nextCard];
        game.nextCard++;
    }
    //Draw 2 cards for dealer 
    for (int i = 0; i < 2; i++)
    {
        game.dealerCards[i] = game.deck[game.nextCard];
        game.nextCard++;
    }
    //Calculate both totals for dealer ad player.
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount, 0);
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount, 0);

    //Queue animations , player draw first card , dealer draw first then player draw 2nd 
    for (int i = 0; i < 2; i++)
    {
        game = startPlayerDraw(game, i);
        game = startDealerDraw(game, i);
    }
    return game;
}

//Dealer draw card and then update the total
static blackjackGame dealerDrawCard(blackjackGame game)
{
    
    //Dealer currently has 2 cards , (array start from 0 so array index 2 is empty)
    int cardIndex = game.dealerCardCount;

    //Copy the next card straight into the empty hand slot
    game.dealerCards[cardIndex] = game.deck[game.nextCard];
    game.nextCard++;        //Increment the position for next card in the deck 
    game.dealerCardCount++; //Increase the count for hand size 
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount, 0); //Calculate new dealer total 
    game = startDealerDraw(game, cardIndex); //Animate the same slot we just filled
    return game;
}

//Draw a card when the player clicks Hit
static blackjackGame hit(blackjackGame game)
{
    //Wait for card to finish animation
    if (game.animation.count > 0)
    {
        return game; 
    }

    //Cant draw more than 5 
    if (game.playerCardCount >= maxHandSize)
    {
        return game; 
    }

    int cardIndex = game.playerCardCount; 
    //Copy the next card straight into the empty hand slot
    game.playerCards[cardIndex] = game.deck[game.nextCard];
    game.nextCard++;        //Increment the position for next card in the deck 
    game.playerCardCount++; //Increase the count for hand size 
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount, 0);     //Calculate new player total 
    game = startPlayerDraw(game, cardIndex); //Animate the same slot we just filled

    
    if (game.playerTotal > 21)
    {
        //Flip the dealer card 
        game = revealDealerCard(game); 
    }
    return game;
}

//Dealer will proceed to draw card and game will end 
static blackjackGame stand(blackjackGame game)
{
    //Wait for card to finish animation
    if (game.animation.count > 0)
    {
        return game; 
    }

    //Flip dealer first card before drawing more cards
    game = revealDealerCard(game);

    //Dealer will as long as its total is less than (20) preset and its hand is less than 5 
    while (game.dealerTotal < dealerStandScore && game.dealerCardCount < maxHandSize)
    {
        game = dealerDrawCard(game);
    }
    //Show the result after the animations have finished 
    if (game.animation.count == 0)
    {
        game = finishRound(game);
    }
    return game;
}

//Draw the button , enabled only changes its opacity
//Hit and Stand stay at normal opacity while cards move
static void drawButton(CP_Image image, button currentButton, bool enabled)
{
    //Get mouse position to check if it is over the button
    float mouseX = CP_Input_GetMouseX();
    float mouseY = CP_Input_GetMouseY();
    int opacity = 255;
    if (enabled == false)
    {
        opacity = 110;
    }
    else if (IsMouseOverButton(mouseX, mouseY, currentButton) != 0)
    {
        opacity = 220;
    }
    drawBlackjackImage(image, currentButton.x, currentButton.y, currentButton.width, currentButton.height, opacity);
    if (currentButton.label[0] != '\0')
    {
        CP_Settings_Fill(CP_Color_Create(25, 16, 18, opacity));
        CP_Settings_TextSize(currentButton.height * 0.48f);
        CP_Font_DrawText(currentButton.label, currentButton.x, currentButton.y);
    }
}

//Calculate card positions like Layout in Card Logic
static float layoutHand(float x[maxHandSize], int cardCount, blackjackLayout layout)
{
    if (cardCount == 0)
    {
        return 0.0f;
    }

    //At width 1920 , gap is 1920 / 160 = 12 and side space is 1920 / 55 = 35
    float gap = CP_System_GetWindowWidth() / 160.0f;        //Space between the cards
    float sidePadding = CP_System_GetWindowWidth() / 55.0f; //Space at each side of the hand
    float cardWidth = layout.cardWidth;                     //Get the normal card width first

    //Gap count is card count minus 1
    int gapCount = cardCount - 1;
    float totalGapWidth = gapCount * gap;
    float totalSidePadding = 2.0f * sidePadding;
    //Remove side space and gaps , divide the space left by card count
    float spaceForCards = layout.width - totalSidePadding - totalGapWidth;
    float roomPerCard = spaceForCards / cardCount;
    if (cardWidth > roomPerCard)
    {
        cardWidth = roomPerCard; //Make cards smaller so all can fit
    }

    //Row width = all card widths + all gaps
    float rowWidth = cardCount * cardWidth + totalGapWidth;
    //Get X for the first card
    //Middle X - half row width + half card width gives first card X
    float firstCardX = layout.center - rowWidth / 2.0f + cardWidth / 2.0f;

    //Next card moves right by card width plus gap
    //Multiply card width plus gap by i to get each card position
    for (int i = 0; i < cardCount; i++)
    {
        x[i] = firstCardX + i * (cardWidth + gap);
    }
    return cardWidth; //Return the width for drawing and animating cards
}

//Count player cards that arrived and leave space for the moving card
static int getPlayerSlotCount(blackjackGame game)
{
    int slotCount = game.playerVisibleCount;
    if (game.animation.count > 0)
    {
        drawRequest request = game.animation.queue[0];
        if (request.dealerCard == false)
        {
            slotCount++; //Leave 1 slot for the player card still moving
        }
    }
    return slotCount;
}

//Count dealer cards that arrived and leave space for the moving card
static int getDealerSlotCount(blackjackGame game)
{
    int slotCount = game.dealerVisibleCount;
    if (game.animation.count > 0)
    {
        drawRequest request = game.animation.queue[0];
        if (request.dealerCard == true && request.revealCard == false)
        {
            slotCount++; //Only a new card needs another slot , a flip uses the same slot
        }
    }
    return slotCount;
}

//Draw the cards from dealer hand
static void drawDealerHand(blackjackGame game, blackjackLayout layout)
{

    int slotCount = getDealerSlotCount(game);
    bool firstCardFlipping = false;
    if (game.animation.count > 0)
    {
        drawRequest request = game.animation.queue[0]; //Get the animation currently playing
        if (request.revealCard == true)
        {
            firstCardFlipping = true; //Draw_Anim draws the dealer card during its flip
        }
    }

    float cardX[maxHandSize] = {};
    float cardWidth = layoutHand(cardX, slotCount, layout);
    float cardHeight = cardWidth * 1.4f;

    for (int i = 0; i < game.dealerVisibleCount; i++)
    {
        if (firstCardFlipping == true && i == 0)
        {
            continue; //Skip this card here because Draw_Anim is drawing its flip
        }
        if (i == 0 && game.dealerRevealed == false)
        {
            drawCardBack(cardX[i], layout.dealerCardsY, cardWidth, cardHeight);
        }
        else
        {
            drawPlayingCard(game.dealerCards[i], cardX[i], layout.dealerCardsY, cardWidth, cardHeight, game.dealerLost);
        }
    }
}

//Draw the cards from player hand
static void drawPlayerHand(blackjackGame game, blackjackLayout layout)
{

    int slotCount = getPlayerSlotCount(game);
    float cardX[maxHandSize] = {};
    float cardWidth = layoutHand(cardX, slotCount, layout);
    float cardHeight = cardWidth * 1.4f;
    for (int i = 0; i < game.playerVisibleCount; i++)
    {
        drawPlayingCard(game.playerCards[i], cardX[i], layout.playerCardsY, cardWidth, cardHeight, game.playerLost);
    }
}

//Set card positions here , animation.cpp moves the cards
static blackjackGame setupDraw(blackjackGame game, blackjackLayout layout)
{
    if (game.animation.count == 0)
    {
        return game;
    }
    //Get the current request , change its positions and save it back
    drawRequest request = game.animation.queue[0];
    int slotCount;
    if (request.dealerCard == true)
    {
        slotCount = getDealerSlotCount(game);
        request.toY = layout.dealerCardsY;
    }
    else
    {
        slotCount = getPlayerSlotCount(game);
        request.toY = layout.playerCardsY;
    }
    float x[maxHandSize] = {};
    //Use the same hand layout so the moving card fits its slot
    request.toWidth = layoutHand(x, slotCount, layout);
    request.toX = x[request.cardIndex];
    if (request.revealCard == true)
    {
        //Flip dealer first card at its current hand position
        request.flipX = request.toX;
        request.flipY = request.toY;
        request.fromWidth = request.toWidth;
    }
    else
    {
        //New cards start at the deck and move to the hand
        request.flipX = layout.center;
        request.flipY = layout.deckY;
        request.fromWidth = layout.deckWidth;
    }
    game.animation.queue[0] = request; //Save these positions for the animation to use
    return game;
}

//Update the current card animation and check if it finished
static blackjackGame updateDrawing(blackjackGame game, blackjackLayout layout)
{
    game = setupDraw(game, layout);                    //Update positions if window size or hand size changed
    drawRequest currentCard = game.animation.queue[0]; //Save which card is moving before its animation finishes
    int cardsBefore = game.animation.count;            //Get how many animations there are before updating
    game.animation = Update_Draw(game.animation);      //Save the animation progress
    if (game.animation.count < cardsBefore)            //Count goes down when a card animation finishes
    {
        //currentCard stores the finished card , queue slot 0 may now be the next card
        if (currentCard.revealCard == true)
        {
            game.dealerRevealed = true;
        }
        else if (currentCard.dealerCard == true)
        {
            game.dealerVisibleCount++;
        }
        else
        {
            game.playerVisibleCount++;
        }
        //Wait for all animations before checking if Blackjack should end
        if (game.animation.count == 0)
        {
            if (game.playerTotal > 21)
            {
                game = finishRound(game); //End the round after the last card finishes moving
            }
            else if (currentCard.revealCard == true)
            {
                game = finishRound(game);
            }
            //Dealer starts with 2 cards , more than 2 means it drew after Stand
            else if (currentCard.dealerCard == true && game.dealerCardCount > 2)
            {
                game = finishRound(game);
            }
        }
    }
    return game;
}

//Draw the border behind dealer or player cards
static void drawHandBox(CP_Image image, blackjackLayout layout, float titleY)
{
    float borderWidth = layout.width * 0.87f;
    float borderHeight = borderWidth * 187.0f / 370.0f;
    float borderY = titleY + borderHeight * 0.40f;
    drawBlackjackImage(image, layout.center, borderY, borderWidth, borderHeight, 255);
}

//Draw more of the background as the tab opens
static void drawPanel(blackjackGame game, blackjackLayout layout)
{
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    float visibleHeight = layout.height * game.panelMovement;
    float imageWidth = (float)CP_Image_GetWidth(blackjackPanelImage);
    float imageHeight = (float)CP_Image_GetHeight(blackjackPanelImage) * game.panelMovement;
    //Draw only the open part of the image so it does not get squashed
    CP_Image_DrawSubImage(blackjackPanelImage, layout.center, layout.top + visibleHeight / 2.0f, layout.width,
                          visibleHeight, 0.0f, 0.0f, imageWidth, imageHeight, 255);
    //Always draw the spade button
    drawButton(blackjackTabImage, game.tab, true);
}

//Draw win , lose or draw text and fade it over 3 seconds
static void drawResultText(blackjackGame game, blackjackLayout layout)
{
    if (game.resultTime >= resultFadeSeconds)
    {
        return; //Stop drawing the result text after 3 seconds
    }
    CP_Image image = blackjackDrawImage;
    if (game.playerLost == true)
    {
        image = blackjackLoseImage;
    }
    else if (game.dealerLost == true)
    {
        image = blackjackWinImage;
    }
    if (image != NULL)
    {
        //Fade progress 0 means just started , 1 means finished
        float fadeProgress = game.resultTime / resultFadeSeconds;
        float visibleAmount = 1.0f - fadeProgress;
        int opacity = (int)(255.0f * visibleAmount);
        float width = layout.width * 0.80f;
        float imageHeight = (float)CP_Image_GetHeight(image);
        float imageWidth = (float)CP_Image_GetWidth(image);
        float height = width * imageHeight / imageWidth; //Keep the image ratio
        drawBlackjackImage(image, layout.center, layout.resultY, width, height, opacity);
    }
}

//Draw the deck in the middle of Blackjack
static void drawBlackjackDeck(blackjackLayout layout)
{
    //Use the same card back for deck and hidden dealer card
    float deckHeight = layout.deckWidth * 1.4f;
    float stackHeight = layout.deckWidth * 106.0f / 635.0f;
    //Put the stack under the card back with 2 pixels overlap
    float stackY = layout.deckY + deckHeight / 2.0f + stackHeight / 2.0f - 2.0f;
    drawBlackjackImage(blackjackDeckStack, layout.center, stackY, layout.deckWidth, stackHeight, 255);
    drawCardBack(layout.center, layout.deckY, layout.deckWidth, deckHeight);
}

//Draw score boxes , arrows and card totals
static void drawBlackjackScores(blackjackGame game, blackjackLayout layout)
{
    //Dealer total on left , player total on right
    float counterWidth = layout.width * 0.17f;
    float counterHeight = counterWidth * 89.0f / 76.0f;
    float dealerCounterX = layout.left + layout.width * 0.20f;
    float playerCounterX = layout.left + layout.width * 0.80f;
    drawBlackjackImage(blackjackCounterImage, dealerCounterX, layout.deckY, counterWidth, counterHeight, 255);
    drawBlackjackImage(blackjackCounterImage, playerCounterX, layout.deckY, counterWidth, counterHeight, 255);
    float arrowWidth = layout.width * 0.13f;
    float arrowHeight = arrowWidth * 30.0f / 58.0f;
    //Half box height + half arrow height makes their edges touch
    float arrowOffset = (counterHeight + arrowHeight) / 2.0f;
    float dealerArrowY = layout.deckY - arrowOffset;
    float playerArrowY = layout.deckY + arrowOffset;
    drawBlackjackImage(blackjackArrowUp, dealerCounterX, dealerArrowY, arrowWidth, arrowHeight, 255);
    drawBlackjackImage(blackjackArrowDown, playerCounterX, playerArrowY, arrowWidth, arrowHeight, 255);

    int firstDealerCard = 0;
    if (game.dealerRevealed == false)
    {
        firstDealerCard = 1; //Start from index 1 so the hidden card is not counted in the shown score
    }
    int dealerScore = calculateTotal(game.dealerCards, game.dealerVisibleCount, firstDealerCard);
    int playerScore = calculateTotal(game.playerCards, game.playerVisibleCount, 0);
    char text[32];
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(38.0f * layout.textScale);
    sprintf_s(text, 32, "%d", dealerScore);
    CP_Font_DrawText(text, dealerCounterX, layout.deckY);
    sprintf_s(text, 32, "%d", playerScore);
    CP_Font_DrawText(text, playerCounterX, layout.deckY);
}

//Draw the coin image and how many coins the player has
static void drawBlackjackCoins(blackjackGame game, blackjackLayout layout)
{
    char text[32]; //Store the coin text here before drawing it
    float coinWidth = layout.width * 0.15f;
    drawBlackjackImage(blackjackCoinImage, layout.left + layout.width * 0.27f, layout.coinsY, coinWidth,
                       coinWidth * 65.0f / 70.0f, 255);
    CP_Settings_TextSize(34.0f * layout.textScale);
    sprintf_s(text, 32, "%d COINS", game.coins);
    CP_Font_DrawText(text, layout.left + layout.width * 0.60f, layout.coinsY);
}

//Draw Hit and Stand or Start and Try Again
static void drawBlackjackControls(blackjackGame game, blackjackLayout layout)
{
    if (game.active == true)
    {
        //Keep Hit and Stand at normal opacity during animations
        //Hit and Stand wait for card animations before acting
        drawButton(blackjackBlueButton, game.hitButton, true);
        drawButton(blackjackRedButton, game.standButton, true);
    }
    else
    {
        //Fade Start or Try Again if the player has no coins
        if (game.coins <= 0)
        {
            drawButton(blackjackBlueButton, game.playAgainButton, false);
            CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
            CP_Settings_TextSize(15.0f * layout.textScale);
            CP_Font_DrawText("Earn a coin on your next turn", layout.center,
                             layout.buttonY - layout.buttonHeight * 0.8f);
        }
        else
        {
            drawButton(blackjackBlueButton, game.playAgainButton, true);
        }
        if (game.roundFinished == true)
        {
            drawResultText(game, layout); //Draw the result text
        }
    }
}

//Draw Blackjack images , cards , totals and buttons
static void drawGame(blackjackGame game, blackjackLayout layout)
{
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    drawPanel(game, layout);
    if (game.panelMovement < 1.0f)
    {
        return; //Wait for the tab to fully open before drawing inside it
    }

    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(61.0f * layout.textScale);
    CP_Font_DrawText("BLACKJACK", layout.center, layout.top + layout.height * 0.12f);
    drawHandBox(blackjackDealerBorder, layout, layout.dealerTitleY);
    drawHandBox(blackjackPlayerBorder, layout, layout.playerTitleY);
    CP_Settings_TextSize(24.0f * layout.textScale);
    CP_Font_DrawText("DEALER", layout.center, layout.dealerTitleY);
    CP_Font_DrawText("PLAYER", layout.center, layout.playerTitleY);
    drawDealerHand(game, layout);
    drawPlayerHand(game, layout);

    drawBlackjackDeck(layout);
    Draw_Anim(game.animation);
    drawBlackjackScores(game, layout);
    drawBlackjackCoins(game, layout);
    drawBlackjackControls(game, layout);
}

//Add time for the result to fade , stop at 3 seconds
static blackjackGame updateResultFade(blackjackGame game)
{
    if (game.roundFinished == false)
    {
        return game; //Game has not ended so no result to fade
    }

    game.resultTime += CP_System_GetDt();
    if (game.resultTime > resultFadeSeconds)
    {
        game.resultTime = resultFadeSeconds; //Keep the timer at 3 seconds
    }
    return game;
}

//Check the buttons when left mouse is clicked
static blackjackGame checkBlackjackButtons(blackjackGame game, float mouseX, float mouseY)
{
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) == 0)
    {
        return game; //Nothing was clicked so return
    }

    //Spade button still works during animations
    if (IsMouseOverButton(mouseX, mouseY, game.tab) != 0)
    {
        if (game.panelOpen == true)
        {
            game.panelOpen = false;
        }
        else
        {
            game.panelOpen = true;
        }
        return game; //Spade was clicked so skip the other buttons
    }
    if (game.panelOpen == false)
    {
        return game; //Tab is closed so skip the buttons inside
    }
    if (game.panelMovement < 1.0f)
    {
        return game; //Wait for the tab to finish opening
    }

    if (game.active == false)
    {
        if (IsMouseOverButton(mouseX, mouseY, game.playAgainButton) != 0)
        {
            game = startRound(game); //Use this button for Start and Try Again
        }
    }
    else
    {
        if (IsMouseOverButton(mouseX, mouseY, game.hitButton) != 0)
        {
            game = hit(game);
        }
        else if (IsMouseOverButton(mouseX, mouseY, game.standButton) != 0)
        {
            game = stand(game);
        }
    }
    return game;
}

//Update this player's Blackjack then draw it
static blackjackGame updateGame(blackjackGame game, bool leftSide, float boardCenterX, float squareSize)
{
    float mouseX = CP_Input_GetMouseX();
    float mouseY = CP_Input_GetMouseY();
    blackjackLayout layout = setupBlackjackLayout(leftSide, boardCenterX, squareSize);

    //Keep card animations and result timer running even when tab is closed
    game = updateDrawing(game, layout);
    game = updateResultFade(game);

    //Set button positions , check clicks then update the button text
    game = setupBlackjackButtons(game, layout, leftSide);
    game = checkBlackjackButtons(game, mouseX, mouseY);
    game = setupBlackjackButtons(game, layout, leftSide);

    //Update tab movement then set positions for any new card animation
    game.panelMovement = Update_Dropdown(game.panelMovement, game.panelOpen);
    game = setupDraw(game, layout);
    drawGame(game, layout);
    return game;
}

//Make a grey card image using the average of red , green and blue
static CP_Image createGrayCard(CP_Image image)
{
    if (image == NULL)
    {
        return NULL;
    }
    int width = CP_Image_GetWidth(image);
    int height = CP_Image_GetHeight(image);
    int pixelCount = width * height;
    CP_Color* pixels = (CP_Color*)malloc(pixelCount * sizeof(CP_Color)); //Make space to store the image pixels
    if (pixels == NULL)
    {
        return NULL;
    }
    CP_Image_GetPixelData(image, pixels); //Get the pixels from the original image
    for (int i = 0; i < pixelCount; i++)
    {
        int gray = (pixels[i].r + pixels[i].g + pixels[i].b) / 3;
        //Set red , green and blue to the same value to make grey
        pixels[i].r = (unsigned char)gray;
        pixels[i].g = (unsigned char)gray;
        pixels[i].b = (unsigned char)gray;
        //Leave alpha the same so transparent parts stay transparent
    }
    CP_Image grayImage = CP_Image_CreateFromData(width, height, (unsigned char*)pixels);
    free(pixels); //Free the temporary pixels after creating the grey image
    return grayImage;
}

//Free the image and return NULL for its stored handle
static CP_Image freeBlackjackImage(CP_Image image)
{
    CP_Image_Free(image);
    return NULL;
}

//Load the 10 card images and create their grey versions
static void loadBlackjackCardImages(void)
{
    //Use slots 1 to 10 so card number matches image number , slot 0 is unused
    for (int i = 1; i <= 10; i++)
    {
        char path[64];
        sprintf_s(path, 64, "Assets/Blackjack/Blackjack_Card_%d.png", i);
        //Load the image if it has not been loaded yet
        if (blackjackCardImages[i] == NULL)
        {
            blackjackCardImages[i] = CP_Image_Load(path);
        }
        if (blackjackGrayCardImages[i] == NULL)
        {
            blackjackGrayCardImages[i] = createGrayCard(blackjackCardImages[i]);
        }
    }
    if (blackjackBackImage == NULL)
    {
        blackjackBackImage = CP_Image_Load("Assets/Cards/Card_Back.png");
    }
}

//Load images for the tab , buttons and result text
static void loadBlackjackPanelImages(void)
{
    //Only load images that have not been loaded yet
    if (blackjackPanelImage == NULL)
    {
        blackjackPanelImage = CP_Image_Load("Assets/Background/Background_Blackjack.png");
    }
    if (blackjackTabImage == NULL)
    {
        blackjackTabImage = CP_Image_Load("Assets/Background/Background_Blackjack_Button.png");
    }
    if (blackjackDealerBorder == NULL)
    {
        blackjackDealerBorder = CP_Image_Load("Assets/Background/Background_Blackjack_DealerBorder.png");
    }
    if (blackjackPlayerBorder == NULL)
    {
        blackjackPlayerBorder = CP_Image_Load("Assets/Background/Background_Blackjack_PlayerBorder.png");
    }
    if (blackjackCounterImage == NULL)
    {
        blackjackCounterImage = CP_Image_Load("Assets/Background/Background_Blackjack_Counter.png");
    }
    if (blackjackCoinImage == NULL)
    {
        blackjackCoinImage = CP_Image_Load("Assets/Background/Background_Blackjack_Coin.png");
    }
    if (blackjackArrowUp == NULL)
    {
        blackjackArrowUp = CP_Image_Load("Assets/Background/Background_Blackjack_Arrowup.png");
    }
    if (blackjackArrowDown == NULL)
    {
        blackjackArrowDown = CP_Image_Load("Assets/Background/Background_Blackjack_Arrowdown.png");
    }
    if (blackjackBlueButton == NULL)
    {
        blackjackBlueButton = CP_Image_Load("Assets/Background/Background_Button_Blue.png");
    }
    if (blackjackRedButton == NULL)
    {
        blackjackRedButton = CP_Image_Load("Assets/Background/Background_Button_Red.png");
    }
    if (blackjackDeckStack == NULL)
    {
        blackjackDeckStack = CP_Image_Load("Assets/Background/Background_Card_Stack.png");
    }
    if (blackjackWinImage == NULL)
    {
        blackjackWinImage = CP_Image_Load("Assets/Blackjack/Blackjack_Result_Win.png");
    }
    if (blackjackLoseImage == NULL)
    {
        blackjackLoseImage = CP_Image_Load("Assets/Blackjack/Blackjack_Result_Lose.png");
    }
    if (blackjackDrawImage == NULL)
    {
        blackjackDrawImage = CP_Image_Load("Assets/Blackjack/Blackjack_Result_Draw.png");
    }
}

//Load images , give each player 1 coin and close their tab
void blackjackInit(bool versusMode)
{
    loadBlackjackCardImages();
    loadBlackjackPanelImages();

    //Clear both Blackjack games before setting their coins and player IDs
    twoPlayerMode = versusMode;
    blackjackPrimary = {};
    blackjackSecondary = {};
    blackjackPrimary.coins = 1;
    blackjackSecondary.coins = 1;
    //Use ability hand IDs here , these are different from chess turn values
    blackjackPrimary.cardLogicPlayerId = 1;   //Black , right hand
    blackjackSecondary.cardLogicPlayerId = 0; //White , left hand
    srand((unsigned int)time(NULL));
}

//Update Blackjack every frame
void blackjackUpdate(float boardCenterX, float squareSize)
{
    //Primary is the right player , Black in two player mode
    //Keep this tab on the same side as its ability hand
    //leftSide false puts this tab on the right
    blackjackPrimary = updateGame(blackjackPrimary, false, boardCenterX, squareSize);
    //Secondary is White on the left , only show it in two player mode
    //leftSide true puts this player's separate Blackjack on the left
    if (twoPlayerMode == true)
    {
        blackjackSecondary = updateGame(blackjackSecondary, true, boardCenterX, squareSize);
    }
}

//Free the shared Blackjack images when leaving the chess game
void blackjackExit(void)
{
    //Only free slots 1 to 10 , slot 0 is unused
    for (int i = 1; i <= 10; i++)
    {
        blackjackCardImages[i] = freeBlackjackImage(blackjackCardImages[i]);
        blackjackGrayCardImages[i] = freeBlackjackImage(blackjackGrayCardImages[i]);
    }
    blackjackBackImage = freeBlackjackImage(blackjackBackImage);
    blackjackPanelImage = freeBlackjackImage(blackjackPanelImage);
    blackjackTabImage = freeBlackjackImage(blackjackTabImage);
    blackjackDealerBorder = freeBlackjackImage(blackjackDealerBorder);
    blackjackPlayerBorder = freeBlackjackImage(blackjackPlayerBorder);
    blackjackCounterImage = freeBlackjackImage(blackjackCounterImage);
    blackjackCoinImage = freeBlackjackImage(blackjackCoinImage);
    blackjackArrowUp = freeBlackjackImage(blackjackArrowUp);
    blackjackArrowDown = freeBlackjackImage(blackjackArrowDown);
    blackjackBlueButton = freeBlackjackImage(blackjackBlueButton);
    blackjackRedButton = freeBlackjackImage(blackjackRedButton);
    blackjackDeckStack = freeBlackjackImage(blackjackDeckStack);
    blackjackWinImage = freeBlackjackImage(blackjackWinImage);
    blackjackLoseImage = freeBlackjackImage(blackjackLoseImage);
    blackjackDrawImage = freeBlackjackImage(blackjackDrawImage);
    blackjackPrimary = {};
    blackjackSecondary = {};
}

//Give a coin when the player's chess turn starts
void blackjackAddCoin(int turn)
{
    //Chess turn 0 means TURN_PLAYER , 1 means TURN_OPPONENT
    //These turn values are different from the ability hand IDs
    //Give primary player 1 coin for turn 0
    if (turn == 0)
    {
        blackjackPrimary.coins++;
    }
    //Give secondary player 1 coin for turn 1 in two player mode
    //AI turn does not give coins in single player
    else if (turn == 1 && twoPlayerMode == true)
    {
        blackjackSecondary.coins++;
    }
}

void blackjackBotPlay(void)
{
    blackjackGame& game = blackjackSecondary;

    game.panelOpen = true;

    if (!game.active && game.coins > 0)
    {
        startRound(game);
    }
    else if (game.active)
    {
        if (game.playerTotal < 17)
        {
            hit(game);
        }
        else
        {
            stand(game);
        }
    }
}
