#include "blackjackengine.h"
#include "cprocessing.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include "../History/history.h"
#include <stdio.h>
#include <cstdlib>
#include <ctime>

//Set max hand size and deck size
//Max 5 cards per hand , deck has 52 cards with 4 of each rank
static const int maxHandSize = 5;
static const int deckSize = 52;
//Dealer stops at this score or when it has 5 cards
static const int dealerStandScore = 18;
//Set how many seconds the result takes to fade
static const float resultFadeSeconds = 3.0f;

//Struct for blackjack game that has the needed variables
struct blackjackGame
{
    bool roundActive;         //True means Blackjack is still being played
    bool panelOpen;      //True to open the tab , false to close it
    float panelProgress; //0 means closed , 1 means fully open
    //panelOpen sets open or close , panelProgress stores how far it has moved
    int coins;                    //Amount of coins this player has
    int rewardPlayerId;        //Set which player gets the ability card
    int playerTotal;              //Total score of the player cards
    int dealerTotal;              //Dealer total including the hidden card
    int playerCards[maxHandSize]; //Player card hand ( max 5 )
    int dealerCards[maxHandSize]; //Dealer card hand ( max 5 )
    int deck[deckSize];           //Array for the full deck
    int nextDeckIndex;                 //Array index for the next card in the deck
    int playerCardCount;          //Player card count including cards still moving
    int dealerCardCount;          //Dealer card count including cards still moving
    //Cards are stored first , visible count only goes up when they finish moving
    int playerVisibleCount;  //How many player cards finished moving
    int dealerVisibleCount;  //How many dealer cards finished moving
    bool dealerRevealed;     //True shows dealer first card , false keeps it hidden
    //Each tab has its own animations , animation.cpp runs them
    drawAnimation animation; //Store this tab's card animations and their progress
    bool roundFinished;      //True when Blackjack has finished
    bool playerLost;         //True makes player cards faded
    bool dealerLost;         //True makes dealer cards faded
    float resultElapsedSeconds;        //Count seconds for the result to fade
    button tab;              //Button to open or close Blackjack
    button hitButton;        //Hit button to draw another card
    button standButton;      //Stand button for dealer to finish drawing
    button playAgainButton;  //Start or Try Again button , needs at least 1 coin
    bool hasSplit;             //True after splitting once in this round
    int splitCards[maxHandSize]; //Cards in the second player hand
    int splitTotal;            //Score of the second hand
    int splitCardCount;        //Second hand cards including cards still moving
    int splitVisibleCount;     //Second hand cards that finished moving
    bool playerHandFinished;   //First hand stood or went above 21
    bool splitHandFinished;    //Second hand stood or went above 21
    bool splitHandLost;        //Fade the second hand if it lost
    int winStreak;             //Consecutive winning rounds , a draw keeps this value
    button splitButton;       //Split the original pair into two hands
    button splitHitButton;    //Hit for the second hand
    button splitStandButton;  //Stand for the second hand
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
//updatedGame stores the returned copy , game = updatedGame saves it back
//updatedAnimation does the same for the card animation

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

//Keep the remaining cards , only shuffle again after all 52 cards were drawn
//Return the next card position so the caller can save it
static int checkDeck(int deck[deckSize], int nextDeckIndex)
{
    if (nextDeckIndex >= deckSize)
    {
        shuffleDeck(deck); //Shuffle the deck
        nextDeckIndex = 0; //Check the upcoming card
    }
    return nextDeckIndex;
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

//Draw the card image , fade it if that hand lost
static void drawPlayingCard(int card, float x, float y, float cardWidth, float cardHeight, bool handLost)
{

    if (card > 10)
    {
        card = 10; //Use the 10 image for Jack , Queen and King
    }
    int opacity = 255; //255 is set to fully visible 
    if (handLost == true)
    {
        opacity = 160; //Hand will be faded
    }
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(blackjackCardImages[card], x, y, cardWidth, cardHeight, opacity);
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
    float centerX;       //Middle X of the tab for cards and text
    float cardWidth;    //Card width before making it fit the hand
    float deckWidth;    //Deck width , cards start their animation at this width
    float dealerTitleY; //Y for dealer label
    float dealerCardsY; //Y for dealer cards
    float deckY;        //Y for deck and card flips
    float playerTitleY; //Y for player label
    float playerCardsY; //Y for player cards
    float coinsY;       //Y for coin text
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
    //Start at the top of the window , leave space below the panel
    layout.top = 0.0f;
    layout.height = CP_System_GetWindowHeight() - layout.top - (CP_System_GetWindowHeight() / 54.0f);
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
    layout.centerX = layout.left + layout.width / 2.0f;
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
    layout.buttonY = layout.top + layout.height * 0.94f;
    //Use image ratio 399 x 131 for button height
    layout.buttonHeight = layout.width * 0.42f * 131.0f / 399.0f;
    return layout;
}

//Only the original two equal-value cards can split , and only once
static bool canSplit(blackjackGame game)
{
    if (game.roundActive == false || game.hasSplit == true ||
        game.playerHandFinished == true || game.playerCardCount != 2 || game.animation.count > 0)
    {
        return false;
    }
    //The single-player bot keeps its original rules
    if (twoPlayerMode == false && game.rewardPlayerId == 0)
    {
        return false;
    }
    int firstValue = game.playerCards[0];
    int secondValue = game.playerCards[1];
    if (firstValue > 10) firstValue = 10;
    if (secondValue > 10) secondValue = 10;
    return firstValue == secondValue;
}

//Set button positions and sizes for drawing and clicking
static blackjackGame setupBlackjackButtons(blackjackGame game, blackjackLayout layout, bool leftSide)
{
    game.tab.label = ""; //Leave text empty because the Draw Blackjack tab uses an image
    game.tab.width = layout.width * 0.28f;
    game.tab.height = game.tab.width * 90.0f / 130.0f;
    game.tab.x = layout.left + layout.width * 0.76f;
    if (leftSide == true)
    {
        game.tab.x = layout.left + layout.width * 0.24f;
    }
    game.tab.y = game.tab.height / 2.0f; //Half the height puts the tab's top edge at 0

    game.hitButton.label = "HIT";
    game.hitButton.y = layout.buttonY;
    game.hitButton.height = layout.buttonHeight;

    game.standButton.label = "STAND";
    game.standButton.y = layout.buttonY;
    game.standButton.height = layout.buttonHeight;

    game.playAgainButton.x = layout.centerX;
    game.playAgainButton.y = layout.buttonY;
    game.playAgainButton.width = layout.width * 0.90f;
    game.playAgainButton.height = layout.buttonHeight;

    if (canSplit(game) == true)
    {
        //Make room for three buttons while Split is available
        game.splitButton.label = "SPLIT";
        game.splitButton.x = layout.left + layout.width * 0.81f;
        game.splitButton.y = layout.buttonY;
        game.splitButton.width = layout.width * 0.26f;
        game.splitButton.height = layout.buttonHeight;
        game.hitButton.x = layout.left + layout.width * 0.19f;
        game.standButton.x = layout.centerX;
        game.hitButton.width = layout.width * 0.26f;
        game.standButton.width = layout.width * 0.26f;
    }
    else if (game.hasSplit == true)
    {
        //Each column has its own Hit and Stand button
        game.hitButton.label = "HIT 1";
        game.standButton.label = "STAND 1";
        game.hitButton.x = layout.left + layout.width * 0.14f;
        game.standButton.x = layout.left + layout.width * 0.36f;
        game.hitButton.width = layout.width * 0.20f;
        game.standButton.width = layout.width * 0.20f;
        game.splitHitButton.label = "HIT 2";
        game.splitStandButton.label = "STAND 2";
        game.splitHitButton.x = layout.left + layout.width * 0.64f;
        game.splitStandButton.x = layout.left + layout.width * 0.86f;
        game.splitHitButton.y = game.splitStandButton.y = layout.buttonY;
        game.splitHitButton.width = game.splitStandButton.width = layout.width * 0.20f;
        game.splitHitButton.height = game.splitStandButton.height = layout.buttonHeight;
    }
    else
    {
        game.hitButton.x = layout.left + layout.width * 0.26f;
        game.standButton.x = layout.left + layout.width * 0.74f;
        game.hitButton.width = layout.width * 0.42f;
        game.standButton.width = layout.width * 0.42f;
    }
    return game;
}


static blackjackGame finishRound(blackjackGame game)
{
    if (game.roundFinished == true)
    {
        return game; 
    }

    char buffer[HISTORY_MAXMESSAGE_LENGTH];

    game.roundFinished = true; //All outcomes finish the round
    int winningHands = 0;
    game.playerLost = false;
    game.splitHandLost = false;
    game.dealerLost = false;
    if (game.playerTotal > 21)
    {
        game.playerLost = true; //More than 21 means player lost
        sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] LOST in Blackjack", game.rewardPlayerId ? "PLAYER" : "OPPONENT");
    }
    else if (game.dealerTotal > 21 || game.playerTotal > game.dealerTotal)
    {
        game.dealerLost = true;
        card_logic_award_blackjack_win(game.rewardPlayerId); //Player won , give 1 ability card
        sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] WON in Blackjack", game.rewardPlayerId ? "PLAYER" : "OPPONENT");
    }
    else if (game.playerTotal < game.dealerTotal)
    {
        game.playerLost = true;
        sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] LOST in Blackjack", game.rewardPlayerId ? "PLAYER" : "OPPONENT");
    }
    else
    {
        sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] DRAW in Blackjack", game.rewardPlayerId ? "PLAYER" : "OPPONENT");
    }
    //Same total means draw , neither hand loses and there is no reward

    LogHistoryMessage(buffer);

    //Set these after Blackjack finishes
    game.resultElapsedSeconds = 0.0f;          //Start the result fade timer at 0
    game.roundActive = false;             //Game has finished so start it to false
    game.dealerRevealed = true;      //Show dealer first card and full total
    return game;
}

//Set the image and hand slot for one card animation
static drawRequest makeDrawRequest(int rank, int cardIndex)
{
    drawRequest request = {}; //Start numbers at 0 and booleans at false
    request.cardIndex = cardIndex;
    if (rank > 10)
    {
        rank = 10; //Use the 10 image , keep the original card rank
    }
    request.frontImage = blackjackCardImages[rank];
    request.backImage = blackjackBackImage;
    request.heightRatio = 1.4f; //Card height = card width x 1.4
    //abilityCard stays false for Blackjack
    //setupDraw sets the positions before the card starts moving
    return request;
}

//Queue the animation for this player card
static blackjackGame startPlayerDraw(blackjackGame game, int cardIndex, int handIndex = 0)
{
    int rank = game.playerCards[cardIndex];
    if (handIndex == 1)
    {
        rank = game.splitCards[cardIndex];
    }
    drawRequest request = makeDrawRequest(rank, cardIndex);
    request.blackjackHandIndex = handIndex;
    drawAnimation updatedAnimation = Start_Draw(game.animation, request);
    game.animation = updatedAnimation; //Save the updated animation copy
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
    drawAnimation updatedAnimation = Start_Draw(game.animation, request);
    game.animation = updatedAnimation; //Save the updated animation copy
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
    drawAnimation updatedAnimation = Start_Draw(game.animation, request);
    game.animation = updatedAnimation; //Save the updated animation copy
    return game;
}

//Start a round for this player
static blackjackGame startRound(blackjackGame game)
{
    //Need at least 1 coin to start blackjack
    //Wait for animations to finish 
    if (game.coins <= 0 || game.animation.count > 0)
    {
        return game; 
    }

    //Re intialise some of the boolean values 

    game.coins--;               //Spend one coin
    game.roundActive = true;         //Set game to active
    game.roundFinished = false; 
    game.playerLost = false;    //So neither player nor dealer hand will be faded
    game.dealerLost = false;
    game.hasSplit = false;
    game.splitTotal = 0;
    game.splitCardCount = 0;
    game.splitVisibleCount = 0;
    game.playerHandFinished = false;
    game.splitHandFinished = false;
    game.splitHandLost = false;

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
        game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
        game.playerCards[i] = game.deck[game.nextDeckIndex];
        game.nextDeckIndex++;
    }
    //Draw 2 cards for dealer 
    for (int i = 0; i < 2; i++)
    {
        game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
        game.dealerCards[i] = game.deck[game.nextDeckIndex];
        game.nextDeckIndex++;
    }
    //Calculate both totals for dealer ad player.
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount, 0);
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount, 0);

    //Queue animations , player draw first card , dealer draw first then player draw 2nd 
    for (int i = 0; i < 2; i++)
    {
        blackjackGame updatedGame = startPlayerDraw(game, i);
        game = updatedGame; //Save the updated game copy
        updatedGame = startDealerDraw(game, i);
        game = updatedGame; //Save before starting the next animation
    }
    return game;
}

//Keep one original card in each hand and deal one new card to each
static blackjackGame splitRound(blackjackGame game)
{
    if (canSplit(game) == false)
    {
        return game;
    }
    game.hasSplit = true;
    game.splitCards[0] = game.playerCards[1];
    game.splitCardCount = 2;
    game.playerVisibleCount = 1;
    game.splitVisibleCount = 1;
    //Splitting is free , both hands use the same remaining deck
    game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
    game.playerCards[1] = game.deck[game.nextDeckIndex];
    game.nextDeckIndex++;
    game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
    game.splitCards[1] = game.deck[game.nextDeckIndex];
    game.nextDeckIndex++;
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount, 0);
    game.splitTotal = calculateTotal(game.splitCards, game.splitCardCount, 0);
    blackjackGame updatedGame = startPlayerDraw(game, 1, 0);
    game = updatedGame;
    updatedGame = startPlayerDraw(game, 1, 1);
    game = updatedGame;
    return game;
}

//Dealer draw card and then update the total
static blackjackGame dealerDrawCard(blackjackGame game)
{
    
    //Dealer currently has 2 cards , (array start from 0 so array index 2 is empty)
    int cardIndex = game.dealerCardCount;

    //Copy the next card straight into the empty hand slot
    game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
    game.dealerCards[cardIndex] = game.deck[game.nextDeckIndex];
    game.nextDeckIndex++;        //Increment the position for next card in the deck
    game.dealerCardCount++; //Increase the count for hand size 
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount, 0); //Calculate new dealer total 
    blackjackGame updatedGame = startDealerDraw(game, cardIndex); //Animate the same slot we just filled
    game = updatedGame; //Save the updated game copy
    return game;
}

//Play the dealer once , after every player hand is finished
static blackjackGame playDealer(blackjackGame game)
{
    blackjackGame updatedGame = revealDealerCard(game);
    game = updatedGame;
    bool liveHand = game.playerTotal <= 21;
    if (game.hasSplit == true && game.splitTotal <= 21)
    {
        liveHand = true;
    }
    //No extra dealer cards are needed if every player hand went above 21
    if (liveHand == true)
    {
        while (game.dealerTotal < dealerStandScore && game.dealerCardCount < maxHandSize)
        {
            updatedGame = dealerDrawCard(game);
            game = updatedGame;
        }
    }
    if (game.animation.count == 0)
    {
        updatedGame = finishRound(game);
        game = updatedGame;
    }
    return game;
}

//Draw a card when the player clicks Hit
static blackjackGame hit(blackjackGame game, int handIndex = 0)
{
    //Wait for card to finish animation
    if (game.animation.count > 0)
    {
        return game; 
    }

    //Cant draw more than 5
    if (handIndex == 0)
    {
        if (game.playerHandFinished == true || game.playerCardCount >= maxHandSize) return game;
        int cardIndex = game.playerCardCount;
        //Copy the next card straight into the empty hand slot
        game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
        game.playerCards[cardIndex] = game.deck[game.nextDeckIndex];
        game.nextDeckIndex++;
        game.playerCardCount++;
        game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount, 0);
        blackjackGame updatedGame = startPlayerDraw(game, cardIndex, 0);
        game = updatedGame;
        if (game.playerTotal > 21) game.playerHandFinished = true;
    }
    else
    {
        if (game.hasSplit == false || game.splitHandFinished == true || game.splitCardCount >= maxHandSize) return game;
        int cardIndex = game.splitCardCount;
        game.nextDeckIndex = checkDeck(game.deck, game.nextDeckIndex);
        game.splitCards[cardIndex] = game.deck[game.nextDeckIndex];
        game.nextDeckIndex++;
        game.splitCardCount++;
        game.splitTotal = calculateTotal(game.splitCards, game.splitCardCount, 0);
        blackjackGame updatedGame = startPlayerDraw(game, cardIndex, 1);
        game = updatedGame;
        if (game.splitTotal > 21) game.splitHandFinished = true;
    }
    if (game.playerHandFinished == true &&
        (game.hasSplit == false || game.splitHandFinished == true))
    {
        //Flip the dealer card after the last player card finishes moving
        blackjackGame updatedGame = playDealer(game);
        game = updatedGame;
    }
    return game;
}

//Dealer will proceed to draw card and game will end 
static blackjackGame stand(blackjackGame game, int handIndex = 0)
{
    //Wait for card to finish animation
    if (game.animation.count > 0)
    {
        return game; 
    }

    if (handIndex == 0)
    {
        game.playerHandFinished = true;
    }
    else
    {
        if (game.hasSplit == false) return game;
        game.splitHandFinished = true;
    }
    //Wait for both split hands before revealing or drawing dealer cards
    if (game.playerHandFinished == true &&
        (game.hasSplit == false || game.splitHandFinished == true))
    {
        blackjackGame updatedGame = playDealer(game);
        game = updatedGame;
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

    //For play again button when you have 0 coins 
    if (enabled == false)
    {
        opacity = 110;
    }
    //If mouse is within the range of any button , make it slightly opaque
    else if (mouseX >= currentButton.x - (currentButton.width / 2.0f) &&
             mouseX <= currentButton.x + (currentButton.width / 2.0f) &&
             mouseY >= currentButton.y - (currentButton.height / 2.0f) &&
             mouseY <= currentButton.y + (currentButton.height / 2.0f))
    {
        opacity = 220;
    }

    //Draws the button
   drawBlackjackImage(image, currentButton.x, currentButton.y, currentButton.width, currentButton.height, opacity);

   //Draws the text for the button if its label is not equal to nothing 
    if (currentButton.label[0] != '\0')
    {
        CP_Settings_Fill(CP_Color_Create(25, 16, 18, opacity));
        CP_Settings_TextSize(currentButton.height * 0.48f);
        if (currentButton.width < currentButton.height * 2.0f)
        {
            CP_Settings_TextSize(currentButton.height * 0.27f); //Fit the split-hand labels
        }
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
    float totalGapWidth = (cardCount - 1) * gap;
    //Remove side space and gaps , divide the space left by card count
    float spaceForCards = layout.width - (2.0f * sidePadding) - totalGapWidth;
    float roomPerCard = spaceForCards / cardCount;
    if (cardWidth > roomPerCard)
    {
        cardWidth = roomPerCard; //Make cards smaller so all can fit
    }

    //Row width = all card widths + all gaps
    float rowWidth = cardCount * cardWidth + totalGapWidth;
    //Get X for the first card
    //Middle X - half row width + half card width gives first card X
    float firstCardX = layout.centerX - rowWidth / 2.0f + cardWidth / 2.0f;

    //Next card moves right by card width plus gap
    //Multiply card width plus gap by i to get each card position
    for (int i = 0; i < cardCount; i++)
    {
        x[i] = firstCardX + i * (cardWidth + gap);
    }
    return cardWidth; //Return the width for drawing and animating cards
}

//Count player cards that arrived and leave space for the moving card
static int getPlayerSlotCount(blackjackGame game, int handIndex = 0)
{
    int slotCount = game.playerVisibleCount;
    if (handIndex == 1) slotCount = game.splitVisibleCount;
    if (game.animation.count > 0)
    {
        drawRequest request = game.animation.queue[0];
        if (request.dealerCard == false && request.blackjackHandIndex == handIndex)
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

    int firstCard = 0;
    if (game.animation.count > 0 && game.animation.queue[0].revealCard == true)
    {
        firstCard = 1; //Draw_Anim draws the dealer card during its flip
    }

    float cardX[maxHandSize] = {};
    float cardWidth = layoutHand(cardX, getDealerSlotCount(game), layout);
    float cardHeight = cardWidth * 1.4f;

    for (int i = firstCard; i < game.dealerVisibleCount; i++)
    {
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

//Stack each new card above the previous card with 75 percent overlap
static float layoutSplitHand(float x[maxHandSize], float y[maxHandSize], int count,
                             blackjackLayout layout, int handIndex)
{
    if (count == 0) return 0.0f;
    float centerX = layout.left + layout.width * 0.27f;
    if (handIndex == 1) centerX = layout.left + layout.width * 0.73f;
    float top = layout.playerTitleY + layout.height * 0.035f;
    float bottom = layout.playerCardsY + layout.height * 0.07f;
    float width = layout.cardWidth;
    //Only a quarter of each covered card adds to the full stack height
    float stackParts = 1.0f + (count - 1) * 0.25f;
    float fittingWidth = (bottom - top) / (1.4f * stackParts);
    if (width > fittingWidth) width = fittingWidth;
    float height = width * 1.4f;
    for (int i = 0; i < count; i++)
    {
        x[i] = centerX;
        y[i] = bottom - height / 2.0f - i * height * 0.25f;
    }
    return width;
}

//Draw one split column , oldest card first so new cards cover it
static void drawSplitPlayerHand(blackjackGame game, blackjackLayout layout, int handIndex)
{
    int visibleCount = game.playerVisibleCount;
    bool lost = game.playerLost;
    bool finished = game.playerHandFinished;
    int total;
    if (handIndex == 1)
    {
        visibleCount = game.splitVisibleCount;
        lost = game.splitHandLost;
        finished = game.splitHandFinished;
        total = calculateTotal(game.splitCards, visibleCount, 0);
    }
    else
    {
        total = calculateTotal(game.playerCards, visibleCount, 0);
    }
    float x[maxHandSize] = {};
    float y[maxHandSize] = {};
    float width = layoutSplitHand(x, y, getPlayerSlotCount(game, handIndex), layout, handIndex);
    for (int i = 0; i < visibleCount; i++)
    {
        int card = game.playerCards[i];
        if (handIndex == 1) card = game.splitCards[i];
        drawPlayingCard(card, x[i], y[i], width, width * 1.4f, lost);
    }
    char text[48];
    const char* status = "";
    if (total > 21) status = " BUST";
    else if (game.roundFinished == true)
    {
        if (lost == true) status = " LOSE";
        else if (game.dealerTotal > 21 || total > game.dealerTotal) status = " WIN";
        else status = " DRAW";
    }
    else if (finished == true) status = " STAND";
    sprintf_s(text, 48, "H%d: %d%s", handIndex + 1, total, status);
    float centerX = layout.left + layout.width * 0.27f;
    if (handIndex == 1) centerX = layout.left + layout.width * 0.73f;
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(15.0f * layout.textScale);
    CP_Font_DrawText(text, centerX, layout.playerTitleY + layout.height * 0.018f);
}

//Draw the cards from player hand
static void drawPlayerHand(blackjackGame game, blackjackLayout layout)
{
    if (game.hasSplit == true)
    {
        drawSplitPlayerHand(game, layout, 0);
        drawSplitPlayerHand(game, layout, 1);
        return;
    }

    float cardX[maxHandSize] = {};
    float cardWidth = layoutHand(cardX, getPlayerSlotCount(game), layout);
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
        slotCount = getPlayerSlotCount(game, request.blackjackHandIndex);
        request.toY = layout.playerCardsY;
    }
    float x[maxHandSize] = {};
    //Use the same hand layout so the moving card fits its slot
    if (game.hasSplit == true && request.dealerCard == false)
    {
        float y[maxHandSize] = {};
        request.toWidth = layoutSplitHand(x, y, slotCount, layout, request.blackjackHandIndex);
        request.toY = y[request.cardIndex];
    }
    else
    {
        request.toWidth = layoutHand(x, slotCount, layout);
    }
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
        request.flipX = layout.centerX;
        request.flipY = layout.deckY;
        request.fromWidth = layout.deckWidth;
    }
    game.animation.queue[0] = request; //Save these positions for the animation to use
    return game;
}

//Update the current card animation and check if it finished
static blackjackGame updateDrawing(blackjackGame game, blackjackLayout layout)
{
    blackjackGame updatedGame = setupDraw(game, layout);                    //Update positions if window size or hand size changed
    game = updatedGame; //Save the updated card positions
    drawRequest currentRequest = game.animation.queue[0]; //Save which card is moving before its animation finishes
    int animationsBefore = game.animation.count;            //Get how many animations there are before updating
    drawAnimation updatedAnimation = Update_Draw(game.animation);      //Save the animation progress
    game.animation = updatedAnimation; //Save the updated animation copy
    if (game.animation.count < animationsBefore)            //Count goes down when a card animation finishes
    {
        //currentRequest stores the finished card , queue slot 0 may now be the next card
        if (currentRequest.revealCard == true)
        {
            game.dealerRevealed = true;
        }
        else if (currentRequest.dealerCard == true)
        {
            game.dealerVisibleCount++;
        }
        else if (currentRequest.blackjackHandIndex == 1)
        {
            game.splitVisibleCount++;
        }
        else
        {
            game.playerVisibleCount++;
        }
        //Wait for all animations before checking if Blackjack should end
        if (game.animation.count == 0 && game.playerHandFinished == true &&
            (game.hasSplit == false || game.splitHandFinished == true))
        {
            updatedGame = finishRound(game); //Both hands and all dealer animations are finished
            game = updatedGame;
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
    drawBlackjackImage(image, layout.centerX, borderY, borderWidth, borderHeight, 255);
}

//Draw more of the background as the tab opens
static void drawPanel(blackjackGame game, blackjackLayout layout)
{
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    float visibleHeight = layout.height * game.panelProgress;
    float imageWidth = (float)CP_Image_GetWidth(blackjackPanelImage);
    float imageHeight = (float)CP_Image_GetHeight(blackjackPanelImage) * game.panelProgress;
    //Draw only the open part of the image so it does not get squashed
    CP_Image_DrawSubImage(blackjackPanelImage, layout.centerX, layout.top + visibleHeight / 2.0f, layout.width,
                          visibleHeight, 0.0f, 0.0f, imageWidth, imageHeight, 255);
    //Always draw the blackjack tab button
    drawButton(blackjackTabImage, game.tab, true);
}

//Draw win , lose or draw text and fade it over 3 seconds
static void drawResultText(blackjackGame game, blackjackLayout layout)
{
    if (game.resultElapsedSeconds >= resultFadeSeconds)
    {
        return; //Stop drawing the result text after 3 seconds
    }
    CP_Image image = blackjackDrawImage;
    if (game.playerLost == true || game.splitHandLost == true)
    {
        image = blackjackLoseImage;
    }
    else if (game.dealerLost == true)
    {
        image = blackjackWinImage;
    }
    //Fade progress 0 means just started , 1 means finished
    float fadeProgress = game.resultElapsedSeconds / resultFadeSeconds;
    float visibleAmount = 1.0f - fadeProgress;
    int opacity = (int)(255.0f * visibleAmount);
    float width = layout.width * 0.80f;
    float imageHeight = (float)CP_Image_GetHeight(image);
    float imageWidth = (float)CP_Image_GetWidth(image);
    float height = width * imageHeight / imageWidth; //Keep the image ratio
    //Result uses the same middle Y as the deck
    drawBlackjackImage(image, layout.centerX, layout.deckY, width, height, opacity);
}

//Draw the deck in the middle of Blackjack
static void drawBlackjackDeck(blackjackLayout layout)
{
    //Use the same card back for deck and hidden dealer card
    float deckHeight = layout.deckWidth * 1.4f;
    float stackHeight = layout.deckWidth * 106.0f / 635.0f;
    //Put the stack under the card back with 2 pixels overlap
    float stackY = layout.deckY + deckHeight / 2.0f + stackHeight / 2.0f - 2.0f;
    drawBlackjackImage(blackjackDeckStack, layout.centerX, stackY, layout.deckWidth, stackHeight, 255);
    drawCardBack(layout.centerX, layout.deckY, layout.deckWidth, deckHeight);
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
    drawBlackjackImage(blackjackArrowUp, dealerCounterX, layout.deckY - arrowOffset, arrowWidth, arrowHeight, 255);
    drawBlackjackImage(blackjackArrowDown, playerCounterX, layout.deckY + arrowOffset, arrowWidth, arrowHeight, 255);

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
    if (game.hasSplit == true)
    {
        int splitScore = calculateTotal(game.splitCards, game.splitVisibleCount, 0);
        sprintf_s(text, 32, "%d/%d", playerScore, splitScore);
        CP_Settings_TextSize(26.0f * layout.textScale);
    }
    else
    {
        sprintf_s(text, 32, "%d", playerScore);
    }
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
    sprintf_s(text, 32, "WIN STREAK: %d", game.winStreak);
    CP_Settings_TextSize(16.0f * layout.textScale);
    CP_Font_DrawText(text, layout.centerX, layout.coinsY + layout.height * 0.04f);
}

//Draw Hit and Stand or Start and Try Again
static void drawBlackjackControls(blackjackGame game, blackjackLayout layout)
{
    if (game.roundActive == true)
    {
        //Keep Hit and Stand at normal opacity during animations
        //Hit and Stand wait for card animations before acting
        drawButton(blackjackBlueButton, game.hitButton,
                   game.playerHandFinished == false && game.playerCardCount < maxHandSize);
        drawButton(blackjackRedButton, game.standButton, game.playerHandFinished == false);
        if (game.hasSplit == true)
        {
            drawButton(blackjackBlueButton, game.splitHitButton,
                       game.splitHandFinished == false && game.splitCardCount < maxHandSize);
            drawButton(blackjackRedButton, game.splitStandButton, game.splitHandFinished == false);
        }
        else if (canSplit(game) == true)
        {
            drawButton(blackjackBlueButton, game.splitButton, true);
        }
    }
    else
    {
        //Hit & Stand will be replaced by try again if round is finished
        if (game.roundFinished == true)
        {
            game.playAgainButton.label = "TRY AGAIN";
        }
        else
        {
            game.playAgainButton.label = "START BLACKJACK";
        }

        //Fade Start or Try Again if the player has no coins
        drawButton(blackjackBlueButton, game.playAgainButton, game.coins > 0);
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
    if (game.panelProgress < 1.0f)
    {
        return; //Wait for the tab to fully open before drawing inside it
    }

    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(61.0f * layout.textScale);
    CP_Font_DrawText("BLACKJACK", layout.centerX, layout.top + layout.height * 0.12f);
    drawHandBox(blackjackDealerBorder, layout, layout.dealerTitleY);
    drawHandBox(blackjackPlayerBorder, layout, layout.playerTitleY);
    CP_Settings_TextSize(24.0f * layout.textScale);
    CP_Font_DrawText("DEALER", layout.centerX, layout.dealerTitleY);
    CP_Font_DrawText("PLAYER", layout.centerX, layout.playerTitleY);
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

    game.resultElapsedSeconds += CP_System_GetDt();
    if (game.resultElapsedSeconds > resultFadeSeconds)
    {
        game.resultElapsedSeconds = resultFadeSeconds; //Keep the timer at 3 seconds
    }
    return game;
}

//Check the buttons when left mouse is clicked
static blackjackGame checkBlackjackButtons(blackjackGame game, float mouseX, float mouseY)
{
    //Check left mouse press once for all Blackjack buttons
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) == false)
    {
        return game; //Nothing was clicked so return
    }

    //Checker for Blackjack Tab button
    //Check that the mouse is between the button's left , right , top and bottom edges
    if (mouseX >= game.tab.x - (game.tab.width / 2.0f) &&
        mouseX <= game.tab.x + (game.tab.width / 2.0f) &&
        mouseY >= game.tab.y - (game.tab.height / 2.0f) &&
        mouseY <= game.tab.y + (game.tab.height / 2.0f))
    {
        if (game.panelOpen == true)
        {
            game.panelOpen = false;
        }
        else
        {
            game.panelOpen = true;
        }
        return game; //Draw Blackjack tab was clicked so skip the other buttons
    }
    if (game.panelOpen == false || game.panelProgress < 1.0f)
    {
        return game; //Skip the inside buttons while the tab is closed or opening
    }

    if (game.roundActive == false)
    {
        //Check if mouse is in play again/start box
        if (mouseX >= game.playAgainButton.x - (game.playAgainButton.width / 2.0f) &&
            mouseX <= game.playAgainButton.x + (game.playAgainButton.width / 2.0f) &&
            mouseY >= game.playAgainButton.y - (game.playAgainButton.height / 2.0f) &&
            mouseY <= game.playAgainButton.y + (game.playAgainButton.height / 2.0f))
        {
            blackjackGame updatedGame = startRound(game); //Use this button for Start and Try Again
            game = updatedGame; //Save the new round
        }
    }
    else
    {
        if (canSplit(game) == true &&
            mouseX >= game.splitButton.x - (game.splitButton.width / 2.0f) &&
            mouseX <= game.splitButton.x + (game.splitButton.width / 2.0f) &&
            mouseY >= game.splitButton.y - (game.splitButton.height / 2.0f) &&
            mouseY <= game.splitButton.y + (game.splitButton.height / 2.0f))
        {
            blackjackGame updatedGame = splitRound(game);
            game = updatedGame;
            return game;
        }
        //Check if mouse is in hit box 
        if (mouseX >= game.hitButton.x - (game.hitButton.width / 2.0f) &&
            mouseX <= game.hitButton.x + (game.hitButton.width / 2.0f) &&
            mouseY >= game.hitButton.y - (game.hitButton.height / 2.0f) &&
            mouseY <= game.hitButton.y + (game.hitButton.height / 2.0f))
        {
            blackjackGame updatedGame = hit(game);
            game = updatedGame; //Save the player's draw
        }

        //Check if mouse is in stand box 
        else if (mouseX >= game.standButton.x - (game.standButton.width / 2.0f) &&
                 mouseX <= game.standButton.x + (game.standButton.width / 2.0f) &&
                 mouseY >= game.standButton.y - (game.standButton.height / 2.0f) &&
                 mouseY <= game.standButton.y + (game.standButton.height / 2.0f))
        {
            blackjackGame updatedGame = stand(game);
            game = updatedGame; //Save the dealer's turn
        }
        else if (game.hasSplit == true &&
                 mouseX >= game.splitHitButton.x - (game.splitHitButton.width / 2.0f) &&
                 mouseX <= game.splitHitButton.x + (game.splitHitButton.width / 2.0f) &&
                 mouseY >= game.splitHitButton.y - (game.splitHitButton.height / 2.0f) &&
                 mouseY <= game.splitHitButton.y + (game.splitHitButton.height / 2.0f))
        {
            blackjackGame updatedGame = hit(game, 1);
            game = updatedGame;
        }
        else if (game.hasSplit == true &&
                 mouseX >= game.splitStandButton.x - (game.splitStandButton.width / 2.0f) &&
                 mouseX <= game.splitStandButton.x + (game.splitStandButton.width / 2.0f) &&
                 mouseY >= game.splitStandButton.y - (game.splitStandButton.height / 2.0f) &&
                 mouseY <= game.splitStandButton.y + (game.splitStandButton.height / 2.0f))
        {
            blackjackGame updatedGame = stand(game, 1);
            game = updatedGame;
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
    blackjackGame updatedGame = updateDrawing(game, layout);
    game = updatedGame; //Save the card animation changes
    updatedGame = updateResultFade(game);
    game = updatedGame; //Save the result fade timer

    //Set button positions before checking clicks
    updatedGame = setupBlackjackButtons(game, layout, leftSide);
    game = updatedGame; //Save the button positions
    updatedGame = checkBlackjackButtons(game, mouseX, mouseY);
    game = updatedGame; //Save what the clicked button changed
    //Split can add two buttons this frame , prepare them before drawing
    updatedGame = setupBlackjackButtons(game, layout, leftSide);
    game = updatedGame;

    //Update tab movement then set positions for any new card animation
    float updatedPanelProgress = Update_Dropdown(game.panelProgress, game.panelOpen);
    game.panelProgress = updatedPanelProgress; //Save how far the panel has opened
    updatedGame = setupDraw(game, layout);
    game = updatedGame; //Save the new card animation positions
    drawGame(game, layout);
    return game;
}

//Free the image and return NULL for its stored handle
static CP_Image freeBlackjackImage(CP_Image image)
{
    CP_Image_Free(image);
    return NULL;
}

//Return the existing image , or load it if it has not been loaded yet
static CP_Image loadBlackjackImage(CP_Image image, const char* path)
{
    if (image == NULL)
    {
        return CP_Image_Load(path);
    }
    return image;
}

//Load the 10 card images
static void loadBlackjackCardImages(void)
{
    //Use slots 1 to 10 so card number matches image number , slot 0 is unused
    //Load the image if it has not been loaded yet
    blackjackCardImages[1] = loadBlackjackImage(blackjackCardImages[1], "Assets/Blackjack/Blackjack_Card_1.png");
    blackjackCardImages[2] = loadBlackjackImage(blackjackCardImages[2], "Assets/Blackjack/Blackjack_Card_2.png");
    blackjackCardImages[3] = loadBlackjackImage(blackjackCardImages[3], "Assets/Blackjack/Blackjack_Card_3.png");
    blackjackCardImages[4] = loadBlackjackImage(blackjackCardImages[4], "Assets/Blackjack/Blackjack_Card_4.png");
    blackjackCardImages[5] = loadBlackjackImage(blackjackCardImages[5], "Assets/Blackjack/Blackjack_Card_5.png");
    blackjackCardImages[6] = loadBlackjackImage(blackjackCardImages[6], "Assets/Blackjack/Blackjack_Card_6.png");
    blackjackCardImages[7] = loadBlackjackImage(blackjackCardImages[7], "Assets/Blackjack/Blackjack_Card_7.png");
    blackjackCardImages[8] = loadBlackjackImage(blackjackCardImages[8], "Assets/Blackjack/Blackjack_Card_8.png");
    blackjackCardImages[9] = loadBlackjackImage(blackjackCardImages[9], "Assets/Blackjack/Blackjack_Card_9.png");
    blackjackCardImages[10] = loadBlackjackImage(blackjackCardImages[10], "Assets/Blackjack/Blackjack_Card_10.png");
    blackjackBackImage = loadBlackjackImage(blackjackBackImage, "Assets/Cards/Card_Back.png");
}

//Load images for the tab , buttons and result text
static void loadBlackjackPanelImages(void)
{
    //Only load images that have not been loaded yet
    blackjackPanelImage = loadBlackjackImage(blackjackPanelImage, "Assets/Background/Background_Blackjack.png");
    blackjackTabImage = loadBlackjackImage(blackjackTabImage, "Assets/Background/Background_Blackjack_Button.png");
    blackjackDealerBorder = loadBlackjackImage(blackjackDealerBorder, "Assets/Background/Background_Blackjack_DealerBorder.png");
    blackjackPlayerBorder = loadBlackjackImage(blackjackPlayerBorder, "Assets/Background/Background_Blackjack_PlayerBorder.png");
    blackjackCounterImage = loadBlackjackImage(blackjackCounterImage, "Assets/Background/Background_Blackjack_Counter.png");
    blackjackCoinImage = loadBlackjackImage(blackjackCoinImage, "Assets/Background/Background_Blackjack_Coin.png");
    blackjackArrowUp = loadBlackjackImage(blackjackArrowUp, "Assets/Background/Background_Blackjack_Arrowup.png");
    blackjackArrowDown = loadBlackjackImage(blackjackArrowDown, "Assets/Background/Background_Blackjack_Arrowdown.png");
    blackjackBlueButton = loadBlackjackImage(blackjackBlueButton, "Assets/Background/Background_Button_Blue.png");
    blackjackRedButton = loadBlackjackImage(blackjackRedButton, "Assets/Background/Background_Button_Red.png");
    blackjackDeckStack = loadBlackjackImage(blackjackDeckStack, "Assets/Background/Background_Card_Stack.png");
    blackjackWinImage = loadBlackjackImage(blackjackWinImage, "Assets/Blackjack/Blackjack_Result_Win.png");
    blackjackLoseImage = loadBlackjackImage(blackjackLoseImage, "Assets/Blackjack/Blackjack_Result_Lose.png");
    blackjackDrawImage = loadBlackjackImage(blackjackDrawImage, "Assets/Blackjack/Blackjack_Result_Draw.png");
}

//Load images , give each player 1 coin and close their tab
void blackjackInit(bool useTwoPlayers)
{
    loadBlackjackCardImages();
    loadBlackjackPanelImages();

    //Clear both Blackjack games before setting their coins and player IDs
    twoPlayerMode = useTwoPlayers;
    blackjackPrimary = {};
    blackjackSecondary = {};
    blackjackPrimary.coins = 1;
    blackjackSecondary.coins = 1;
    //Use ability hand IDs here , these are different from chess turn values
    blackjackPrimary.rewardPlayerId = 1;   //Black , right hand
    blackjackSecondary.rewardPlayerId = 0; //White , left hand
    srand((unsigned int)time(NULL));
    //Shuffle each player's deck once when the chess game starts
    shuffleDeck(blackjackPrimary.deck);
    shuffleDeck(blackjackSecondary.deck);
}

//Update Blackjack every frame
void blackjackUpdate(float boardCenterX, float squareSize)
{
    //Primary is the right player , Black in two player mode
    //Keep this tab on the same side as its ability hand
    //leftSide false puts this tab on the right
    blackjackGame updatedGame = updateGame(blackjackPrimary, false, boardCenterX, squareSize);
    blackjackPrimary = updatedGame; //Save this player's updated game
    //Secondary is White on the left , only show it in two player mode
    //leftSide true puts this player's separate Blackjack on the left
    if (twoPlayerMode == true)
    {
        updatedGame = updateGame(blackjackSecondary, true, boardCenterX, squareSize);
        blackjackSecondary = updatedGame; //Save the other player's updated game
    }

}

//Free the shared Blackjack images when leaving the chess game
void blackjackExit(void)
{
    //Free all images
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

    for (int i = 1; i <= 10; i++)
    {
        blackjackCardImages[i] = freeBlackjackImage(blackjackCardImages[i]);
    }

    //Clear all struts values
    blackjackPrimary = {};
    blackjackSecondary = {};
}

//Give a coin when the player's chess turn ends
void blackjackAddCoin(int chessTurn)
{
    //Chess turn 0 means TURN_PLAYER , 1 means TURN_OPPONENT
    //These turn values are different from the ability hand IDs
    //Give primary player 1 coin for turn 0
    if (chessTurn == 0)
    {
        blackjackPrimary.coins++;
        //A new opponent turn starts after the player's turn ends.
        //Allow the bot to start a new Blackjack round.
        blackjackSecondary.roundFinished = false;
    }
    //Give secondary player 1 coin for turn 1 in two player mode
    //AI turn does not give coins in single player
    else if (chessTurn == 1 && twoPlayerMode == true)
    {
        blackjackSecondary.coins++;
        blackjackSecondary.roundFinished = false;
    }
}



void blackjackBotPlay(void)
{
    blackjackGame updatedGame = blackjackSecondary;

    //A finished round must not restart until the next chess turn adds a coin
    //and clears roundFinished.
    if (updatedGame.roundActive == false && updatedGame.roundFinished == false)
    {
        updatedGame = startRound(updatedGame);
    }

    if (updatedGame.roundActive == false || updatedGame.animation.count > 0)
    {
        blackjackSecondary = updatedGame;
        return;
    }

    //Use a simple, deterministic strategy: hit below 17, otherwise stand.
    if (updatedGame.playerTotal < 17 && updatedGame.playerCardCount < maxHandSize)
    {
        updatedGame = hit(updatedGame);
    }
    else
    {
        updatedGame = stand(updatedGame);
    }

    blackjackSecondary = updatedGame;
}

bool blackjackBotTurnComplete(void)
{
    return blackjackSecondary.roundFinished == true
        && blackjackSecondary.roundActive == false
        && blackjackSecondary.animation.count == 0
        && card_logic_secondary_blackjack_draw_active() == false;
}
