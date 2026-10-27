#include "blackjackengine.h"
#include "cprocessing.h"
#include "src/Utils/utils.h"
#include "src/CardLogic/cardlogic.h"
#include <stdio.h>
#include <cstdlib>
#include <ctime>

//Maximum cards in one hand and the full deck size
static const int maxHandSize = 5;
static const int deckSize = 52;

//Struct for blackjack game that has the needed variables
struct blackjackGame
{
    bool active;                 //True while a round is active
    bool panelOpen;              //True while the Blackjack panel is open
    int coins;                   //Amount of coins this player has
    int cardLogicPlayerId;       //Chooses which player's ability hand gets a win reward
    int playerTotal;             //Total score of the player cards
    int dealerTotal;             //Total score of all dealer cards , including the hidden card
    int playerCards[maxHandSize]; //Player card hand ( max 5 )
    int dealerCards[maxHandSize]; //Dealer card hand ( max 5 )
    int deck[deckSize];           //Array for the full deck
    int nextCard;                //Position of the next card to draw
    int playerCardCount;         //Player hand size
    int dealerCardCount;         //Dealer hand size
    BLACKJACK_RESULT result;     //Current Blackjack result
    button tab;                  //Button that opens or closes the panel
    button hitButton;            //Button that draws another card
    button standButton;          //Button that lets the dealer finish drawing
    button playAgainButton;      //Button that starts a round if there is at least one coin
};

//Two structs created for each player , primary & secondary
static blackjackGame blackjackPrimary;
static blackjackGame blackjackSecondary;

//False means single player mode with the panel on the right
static bool twoPlayerMode = false;

//Image slots for the blackjack artwork ( to include Queen , King , Jack later )
static CP_Image blackjackCardImages[10] = {};
//Placeholder image for the hidden dealer card and the deck
static CP_Image blackjackBackImage = NULL;


//Create a new deck and then shuffle it
static void shuffleDeck(blackjackGame& game)
{
    //Create four sets of cards 1 to 13
    //0 % 13 = 0 , then + 1 gives Ace
    //12 % 13 = 12 , then + 1 gives King
    //13 % 13 = 0 , so the next set starts at Ace again
    for (int i = 0; i < deckSize; i++)
        game.deck[i] = (i % 13) + 1;

    //Swap a random card with the last card , then move backwards
    for (int i = deckSize - 1; i > 0; i--)
    {
        int randomPosition = rand() % (i + 1);   //Choose a position from 0 to i
        int savedCard = game.deck[i];            //Save the card at position i
        game.deck[i] = game.deck[randomPosition]; //Put the random card at position i
        game.deck[randomPosition] = savedCard;   //Put the saved card at the random position
    }
    game.nextCard = 0; //Start drawing from the first card after shuffling
}

//Check that each card rank appears no more than 4 times
static bool deckHasOnlyFourOfEachRank(const blackjackGame& game)
{
    //Index 0 is not used , positions 1 to 13 count Ace to King
    int copiesOfRank[14] = {};
    for (int i = 0; i < deckSize; i++)
    {
        int rank = game.deck[i];
        if (rank < 1 || rank > 13) {
            return false; //A rank below 1 or above 13 is not valid
        }
        copiesOfRank[rank]++; //Count every copy of this rank
        if (copiesOfRank[rank] > 4)
            return false; //More than 4 copies of the same rank
    }
    return true; //All card ranks are valid and none appear more than 4 times
}

//Draw the next card from this game's deck
static int drawCard(blackjackGame& game)
{
    //Player and dealer use the same deck , ++ moves to the next position
    return game.deck[game.nextCard++];
}


//Calculate the score after every draw
static int calculateTotal(const int cards[maxHandSize], int cardCount)
{
    int total = 0;
    bool hasAce = false; //Check if any card in the hand is an Ace

    for (int i = 0; i < cardCount; i++)
    {
        //Jack , Queen , King are ranks 11 to 13 but are worth 10 points
        if (cards[i] >= 11)
            total += 10;
        else
            total += cards[i]; //Other cards keep their value , Ace starts as 1

        if (cards[i] == 1)
            hasAce = true; //Remember that the hand has an Ace
    }

    //Make one Ace worth 11 if the total will not go above 21
    //Add 10 because the Ace was already counted as 1
    if (hasAce && total + 10 <= 21)
        total += 10;

    return total;
}


//Show the score of the dealer cards that are revealed
static int calculateShownDealerTotal(const blackjackGame& game)
{
    int shownCards[maxHandSize] = {}; //Array of the dealer face up cards
    int shownCount = 0;     //How many cards are revealed

    for (int i = 0; i < game.dealerCardCount; i++)
    {
        if (i != 0) //Skip the first card because it is hidden
            shownCards[shownCount++] = game.dealerCards[i]; //Store the card and increase the count
    }

    //Calculate the total without including the hidden card
    return calculateTotal(shownCards, shownCount);
}

//Set the card text if its image cannot load
static void formatCard(int card, char text[32])
{
    //Store the card name in text 
    if (card == 1)
        sprintf_s(text, 32, "A");
    else if (card == 11)
        sprintf_s(text, 32, "J");
    else if (card == 12)
        sprintf_s(text, 32, "Q");
    else if (card == 13)
        sprintf_s(text, 32, "K");
    else
        sprintf_s(text, 32, "%d", card); // puts the card number into the text
}

//Draws a card 
static void drawPlayingCard(int card, float x, float y, float cardWidth, float cardHeight)
{
    //Queen , King , Jack use the Card 10 image until their art is ready
    int imageNumber = card > 10 ? 10 : card;
    //Card 1 uses image slot 0, subsequent Cards etc 2 use iamge slot 1 etc 
    CP_Image image = blackjackCardImages[imageNumber - 1];

    if (image != NULL)
    {
        CP_Settings_ImageMode(CP_POSITION_CENTER);
        CP_Image_Draw(image, x, y, cardWidth, cardHeight, 255);
    }
    else
    {
        //Draw a white card with its name if the image cannot load
        CP_Settings_RectMode(CP_POSITION_CENTER);
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Graphics_DrawRect(x, y, cardWidth, cardHeight);
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Settings_TextSize(cardHeight * 0.34f);
        char text[32];
        formatCard(card, text);
        CP_Font_DrawText(text, x, y);
    }
}

//Draw the card back for the hidden dealer card and the deck
static void drawCardBack(float x, float y, float cardWidth, float cardHeight)
{
    //Use the same placeholder image for both card backs
    //Placeholder image to change 
    if (blackjackBackImage != NULL)
    {
        CP_Settings_ImageMode(CP_POSITION_CENTER);
        CP_Image_Draw(blackjackBackImage, x, y, cardWidth, cardHeight, 255);
        return;
    }

    //Draw a plain card back if the image cannot load
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(25, 40, 65, 255));
    CP_Graphics_DrawRect(x, y, cardWidth, cardHeight);
    CP_Settings_Fill(CP_Color_Create(90, 115, 150, 255));
    //Draw a smaller rectangle inside the card back
    CP_Graphics_DrawRect(x, y, cardWidth * 0.82f, cardHeight * 0.87f);
}

//Store the positions and sizes for one Blackjack panel
struct blackjackLayout
{
    float left, top, width, height, center; //Panel position and size
    float cardWidth;                        //Card width before fitting the hand
    float dealerTitleY, dealerCardsY, deckY, playerTitleY, playerCardsY; //Card and title positions
    float totalsY, coinsY, resultY, buttonY, buttonHeight, textScale;    //Text and button sizes
    float popupWidth, popupHeight, popupY; //Result popup size and position
};

//Calculate the panel size and positions from the window size
static blackjackLayout makeLayout(bool leftSide,
    float boardCenterX, float squareSize)
{
    blackjackLayout layout = {};
    //Leave 2% of the window width at the side , minimum 10 pixels
    float margin = CP_System_GetWindowWidth() / 50.0f;
    if (margin < 10.0f) margin = 10.0f;
    //Leave a gap of 12 to 24 pixels between the panel and chess board
    float gapFromBoard = CP_System_GetWindowWidth() * 0.015f;
    if (gapFromBoard < 12.0f) gapFromBoard = 12.0f;
    if (gapFromBoard > 24.0f) gapFromBoard = 24.0f;

    //Four squares to each side of the centre gives the chess board edges
    float boardLeft = boardCenterX - 4.0f * squareSize;
    float boardRight = boardCenterX + 4.0f * squareSize;
    //leftSide true uses the left position , false uses the right position
    layout.left = leftSide ? margin : boardRight + gapFromBoard;
    float panelRight = leftSide ? boardLeft - gapFromBoard : CP_System_GetWindowWidth() - margin;
    layout.width = panelRight - layout.left; //Use the space beside the chess board

    //Keep a minimum panel width if the window is small
    //The panel may overlap the board when there is not enough space
    float minimumWidth = twoPlayerMode ? 140.0f : 220.0f;
    if (layout.width < minimumWidth)
    {
        layout.width = minimumWidth;
        layout.left = leftSide ? margin : CP_System_GetWindowWidth() - margin - minimumWidth;
    }
    layout.center = layout.left + layout.width / 2.0f; //Centre of the panel
    //Leave space above the panel for the Blackjack tab
    layout.top = CP_System_GetWindowHeight() * 0.07f;
    layout.height = CP_System_GetWindowHeight() - layout.top - CP_System_GetWindowHeight() / 54.0f; //Leave space below the panel

    //Set the card size from the window width and height
    //drawHand makes the cards smaller if the hand needs more room
    layout.cardWidth = CP_System_GetWindowWidth() / 16.0f;
    if (layout.cardWidth > CP_System_GetWindowHeight() / 8.0f)
        layout.cardWidth = CP_System_GetWindowHeight() / 8.0f;

    //Set each row from the window height
    //Dealer at the top , deck in the middle , player below the deck
    layout.dealerTitleY = CP_System_GetWindowHeight() * 0.11f;
    layout.dealerCardsY = CP_System_GetWindowHeight() * 0.22f;
    layout.deckY = CP_System_GetWindowHeight() * 0.36f;
    layout.playerTitleY = CP_System_GetWindowHeight() * 0.46f;
    layout.playerCardsY = CP_System_GetWindowHeight() * 0.57f;
    layout.totalsY = CP_System_GetWindowHeight() * 0.71f;
    layout.coinsY = CP_System_GetWindowHeight() * 0.43f;
    layout.buttonHeight = CP_System_GetWindowHeight() / 18.0f; //Button height follows the window height
    if (layout.buttonHeight > 60.0f) layout.buttonHeight = 60.0f;
    //Place the button near the bottom , x and y refer to its centre
    layout.buttonY = CP_System_GetWindowHeight() - CP_System_GetWindowHeight() / 54.0f
        - CP_System_GetWindowHeight() / 60.0f - layout.buttonHeight / 2.0f;
    //Set the result popup size
    layout.popupWidth = CP_System_GetWindowWidth() / 5.0f;
    if (layout.popupWidth > 360.0f) layout.popupWidth = 360.0f;
    //Keep the popup inside its panel
    float popupRoom = layout.width - CP_System_GetWindowWidth() / 40.0f;
    if (layout.popupWidth > popupRoom) layout.popupWidth = popupRoom;
    layout.popupHeight = CP_System_GetWindowHeight() / 5.5f;
    //Keep enough height for the result and button , maximum 190 pixels
    if (layout.popupHeight < layout.buttonHeight + 90.0f) layout.popupHeight = layout.buttonHeight + 90.0f;
    if (layout.popupHeight > 190.0f) layout.popupHeight = 190.0f;
    layout.popupY = CP_System_GetWindowHeight() / 2.0f
        + (layout.top - CP_System_GetWindowHeight() / 54.0f) / 2.0f;
    float resultOffset = CP_System_GetWindowHeight() / 25.0f;
    if (resultOffset > layout.popupHeight / 4.0f) resultOffset = layout.popupHeight / 4.0f;
    layout.resultY = layout.popupY - resultOffset; //Text above the popup centre
    //Scale the text from the window size , maximum 1.3 times its normal size
    layout.textScale = CP_System_GetWindowWidth() / 1920.0f;
    if (layout.textScale > CP_System_GetWindowHeight() / 1080.0f)
        layout.textScale = CP_System_GetWindowHeight() / 1080.0f;
    if (layout.textScale > 1.3f) layout.textScale = 1.3f;
    return layout;
}

//Set the button positions and sizes for drawing and checking clicks
static void setupBlackjackButtons(blackjackGame& game, const blackjackLayout& layout, bool leftSide)
{
    float tabWidth = CP_System_GetWindowWidth() / 12.0f; //Tab width follows the window width
    if (tabWidth > 180.0f) tabWidth = 180.0f;
    if (tabWidth > layout.width) tabWidth = layout.width;
    //Place the tab at the left or right edge of its panel
    //Add or subtract half the width because the tab uses centre coordinates
    float tabX = leftSide ? layout.left + tabWidth / 2.0f : layout.left + layout.width - tabWidth / 2.0f;
    float tabHeight = layout.buttonHeight;
    game.tab = { "BLACKJACK", tabX, layout.top - tabHeight * 0.6f,
        tabWidth, tabHeight, CP_Color_Create(150, 170, 190, 255), CP_Color_Create(180, 200, 220, 255) };

    float buttonPadding = CP_System_GetWindowWidth() / 100.0f; //Space beside and between the buttons
    if (buttonPadding > 24.0f) buttonPadding = 24.0f;
    //Set the button width from the window width
    float buttonWidth = CP_System_GetWindowWidth() / 10.0f;
    if (buttonWidth > 200.0f) buttonWidth = 200.0f;
    //Make the buttons smaller if they do not fit beside each other
    float buttonRoom = (layout.width - 3.0f * buttonPadding) / 2.0f;
    if (buttonWidth > buttonRoom) buttonWidth = buttonRoom;
    //Place Hit and Stand at equal distances from the panel centre
    float hitX = layout.center - (buttonWidth + buttonPadding) / 2.0f;
    float standX = layout.center + (buttonWidth + buttonPadding) / 2.0f;
    game.hitButton = { "HIT", hitX, layout.buttonY, buttonWidth, layout.buttonHeight,
        CP_Color_Create(70, 150, 70, 255), CP_Color_Create(100, 190, 100, 255) };
    game.standButton = { "STAND", standX, layout.buttonY, buttonWidth, layout.buttonHeight,
        CP_Color_Create(170, 70, 70, 255), CP_Color_Create(220, 90, 90, 255) };
    float startWidth = CP_System_GetWindowWidth() / 9.0f; //Width for Start Blackjack and Play Again
    if (startWidth > 220.0f) startWidth = 220.0f;
    float startRoom = layout.popupWidth - 2.0f * buttonPadding;
    if (startWidth > startRoom) startWidth = startRoom;
    //Start Blackjack is at the bottom , Play Again is inside the result popup
    float playAgainOffset = CP_System_GetWindowHeight() / 26.0f;
    //Keep the Play Again button inside the popup on bigger screens
    float popupButtonRoom = layout.popupHeight / 2.0f - layout.buttonHeight / 2.0f - CP_System_GetWindowHeight() / 135.0f;
    if (playAgainOffset > popupButtonRoom) playAgainOffset = popupButtonRoom;
    float startY = game.result == BLACKJACK_ACTIVE ? layout.buttonY : layout.popupY + playAgainOffset;
    game.playAgainButton = { game.result == BLACKJACK_ACTIVE ? "START BLACKJACK" : "PLAY AGAIN",
        layout.center, startY, startWidth, layout.buttonHeight,
        CP_Color_Create(70, 100, 170, 255), CP_Color_Create(100, 130, 210, 255) };
}

//Compare the scores and end the round
static void finishRound(blackjackGame& game)
{
    //Player loses if their total is above 21
    if (game.playerTotal > 21)
        game.result = BLACKJACK_DEALER_WIN;
    //Player wins if the dealer is above 21 or has a lower total
    else if (game.dealerTotal > 21 || game.playerTotal > game.dealerTotal)
        game.result = BLACKJACK_PLAYER_WIN;
    //Dealer wins if their total is higher
    else if (game.playerTotal < game.dealerTotal)
        game.result = BLACKJACK_DEALER_WIN;
    //Same total means a draw
    else
        game.result = BLACKJACK_DRAW;

    //Give the win reward to the ability hand belonging to this player
    //Wait for an empty slot if that ability hand is full
    if (game.result == BLACKJACK_PLAYER_WIN)
        card_logic_award_blackjack_win(game.cardLogicPlayerId);

    //Stop Hit and Stand , the result stays on screen
    game.active = false;
}

//Start a round for this player
static void startRound(blackjackGame& game)
{
    //Do nothing if there are no coins or a round is already active
    if (game.coins <= 0 || game.active)
        return;

    shuffleDeck(game); //Create and shuffle this player's deck
    if (!deckHasOnlyFourOfEachRank(game))
        return; //Do not spend a coin if the deck is invalid

    game.coins--;                    //Spend one coin
    game.active = true;              //Allow Hit and Stand
    game.result = BLACKJACK_ACTIVE;  //Clear the old result
    game.playerCardCount = 2;        //Player starts with two cards
    game.dealerCardCount = 2;        //Dealer starts with two cards
    //Give the player two cards from the shuffled deck
    game.playerCards[0] = drawCard(game);
    game.playerCards[1] = drawCard(game);
    //Give the dealer the next two cards from the same deck
    game.dealerCards[0] = drawCard(game);
    game.dealerCards[1] = drawCard(game);
    //Calculate both totals with Ace and face card values
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount);
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount);
}

//Draw one dealer card and update the dealer total
static void dealerDrawCard(blackjackGame& game)
{
    int dealerCard = drawCard(game);
    game.dealerCards[game.dealerCardCount] = dealerCard; //Store the new card
    game.dealerCardCount++; //Increase the dealer hand size
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount);
}

//Draw a card when the player clicks Hit
static void hit(blackjackGame& game)
{
    //Do nothing if the round is not active or the hand is full
    if (!game.active || game.playerCardCount >= maxHandSize)
        return;

    int newCard = drawCard(game); //Take the next card from the deck
    //Store the card in the next empty slot , then increase the count
    game.playerCards[game.playerCardCount++] = newCard;
    //Recalculate the total because an Ace may change from 11 to 1
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount);

    //End the round if the player goes above 21
    if (game.playerTotal > 21)
    {
        finishRound(game);
        return; //Stop here so the dealer does not draw another card
    }

    //Dealer draws once if their total is below 17 and their hand has space
    /*
    if (game.dealerTotal < 17 && game.dealerCardCount < maxHandSize)
        dealerDrawCard(game);

    //End the round if the dealer goes above 21
    //Otherwise the player can keep hitting or click Stand
    if (game.dealerTotal > 21)
        finishRound(game);
        */
}

//Finish drawing dealer cards when the player clicks Stand
static void stand(blackjackGame& game)
{
    //Do nothing if the round is not active
    if (!game.active)
        return;

    //Dealer keeps drawing until reaching 17 or the hand is full
    while (game.dealerTotal < 17 && game.dealerCardCount < maxHandSize)
        dealerDrawCard(game);
    //Compare the final totals and show the result
    finishRound(game);
}

//Draw the button rectangle and its text
static void drawButton(button& currentButton, float mouseX, float mouseY)
{
    //Use the centre of the button for its x and y position
    CP_Settings_RectMode(CP_POSITION_CENTER);
    //Use the hover colour if the mouse is over the button
    CP_Settings_Fill(IsMouseOverButton(mouseX, mouseY, currentButton) ? currentButton.hoverColor : currentButton.baseColor);
    //Draw the button and then its text in white
    CP_Graphics_DrawRect(currentButton.x, currentButton.y, currentButton.width, currentButton.height);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(currentButton.height * 0.36f);
    CP_Font_DrawText(currentButton.label, currentButton.x, currentButton.y);
}

//Draw the cards in the centre of the panel
static void drawHand(const int cards[maxHandSize], int cardCount, const blackjackLayout& layout, float y,
    bool hideFirstCard)
{
    if (cardCount == 0)
        return; //No cards to draw before the first round

    float gap = CP_System_GetWindowWidth() / 160.0f; //Space between the cards
    float sidePadding = CP_System_GetWindowWidth() / 80.0f; //Space at each side of the hand
    float cardWidth = layout.cardWidth;     //Start with the normal card width

    //Subtract the side spaces and gaps , then divide by the amount of cards
    //Two cards have one gap , five cards have four gaps
    float roomPerCard = (layout.width - 2.0f * sidePadding - (cardCount - 1) * gap) / cardCount;
    if (cardWidth > roomPerCard)
        cardWidth = roomPerCard; //Reduce the width so all cards fit inside the panel

    float cardHeight = cardWidth * 1.4f; //Keep the card image shape
    float rowWidth = cardCount * cardWidth + (cardCount - 1) * gap;
    //Find the centre position of the first card in the row
    float firstCardX = layout.center - rowWidth / 2.0f + cardWidth / 2.0f;

    //Each new card moves right by one card width and one gap
    for (int i = 0; i < cardCount; i++)
    {
        float cardX = firstCardX + i * (cardWidth + gap);
        //Hide the first dealer card while the round is active
        if (hideFirstCard && i == 0)
            drawCardBack(cardX, y, cardWidth, cardHeight);
        else
            drawPlayingCard(cards[i], cardX, y, cardWidth, cardHeight);
    }
}

//Draw a box around a card title and hand
static void drawHandBox(const blackjackLayout& layout, float titleY, float cardsY)
{
    float boxX = layout.left + CP_System_GetWindowWidth() / 160.0f; //Leave space at the panel sides
    float boxY = titleY - CP_System_GetWindowHeight() / 50.0f; //Leave space above the title
    float boxWidth = layout.width - CP_System_GetWindowWidth() / 80.0f;
    float boxBottom = cardsY + layout.cardWidth * 0.7f + 2.0f * layout.textScale;
    float boxHeight = boxBottom - boxY;

    //NoFill draws only the outline , so the cards stay visible
    CP_Settings_RectMode(CP_POSITION_CORNER);
    CP_Settings_NoFill();
    CP_Settings_Stroke(CP_Color_Create(45, 55, 65, 255));
    CP_Settings_StrokeWeight(2.0f * layout.textScale);
    CP_Graphics_DrawRect(boxX, boxY, boxWidth, boxHeight);
    CP_Settings_NoStroke();
}

//Draw this player's Blackjack tab and panel
static void drawGame(blackjackGame& game, const blackjackLayout& layout, float mouseX, float mouseY)
{
    //Always show the Blackjack tab
    drawButton(game.tab, mouseX, mouseY);
    if (!game.panelOpen)
        return; //Stop drawing if the panel is closed

    //Draw the panel from its top left corner
    CP_Settings_RectMode(CP_POSITION_CORNER);
    CP_Settings_Fill(CP_Color_Create(190, 200, 210, 255));
    CP_Graphics_DrawRect(layout.left, layout.top, layout.width, layout.height);

    //Draw one box for the dealer and one for the player
    drawHandBox(layout, layout.dealerTitleY, layout.dealerCardsY);
    drawHandBox(layout, layout.playerTitleY, layout.playerCardsY);

    //Draw the titles above each hand
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(22.0f * layout.textScale);
    CP_Font_DrawText("DEALER CARDS", layout.center, layout.dealerTitleY);
    CP_Font_DrawText("YOUR CARDS", layout.center, layout.playerTitleY);

    //Hide the first dealer card while active , reveal it when the round ends
    drawHand(game.dealerCards, game.dealerCardCount, layout, layout.dealerCardsY, game.active);

    //Draw one card back for the deck in the middle of the panel
    //The deck image cannot be clicked
    float deckWidth = CP_System_GetWindowWidth() / 24.0f;
    if (deckWidth > CP_System_GetWindowHeight() / 12.0f)
        deckWidth = CP_System_GetWindowHeight() / 12.0f;
    if (deckWidth > 85.0f) deckWidth = 85.0f;
    float deckHeight = deckWidth * 1.4f;
    drawCardBack(layout.center, layout.deckY, deckWidth, deckHeight);

    drawHand(game.playerCards, game.playerCardCount, layout, layout.playerCardsY, false);

    //Draw the scores by the hand titles and coins between the hands
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(24.0f * layout.textScale);
    //text holds 31 visible characters and one ending '\0'
    char text[32];
    //sprintf_s stores the score message in text , %d is replaced by the number
    //While the first dealer card is hidden , only count the revealed cards

  

    if (game.active) {

        sprintf_s(text, 32, ": %d ", game.playerTotal);
        CP_Font_DrawText(text, layout.center + CP_System_GetWindowWidth() * 0.047f, layout.playerTitleY); //Draw the score message

        sprintf_s(text, 32, ": %d", calculateShownDealerTotal(game));
        CP_Font_DrawText(text, layout.center + CP_System_GetWindowWidth() * 0.047f, layout.dealerTitleY); //Draw the score message

    }
        sprintf_s(text, 32, "COINS: %d", game.coins);
        CP_Font_DrawText(text, layout.center, layout.coinsY);


    //Show Start Blackjack or the result when a round is not active
    if (!game.active)
    {
        //Only dim the panel if there is a win , loss or draw
        if (game.result != BLACKJACK_ACTIVE)
        {
            //Draw a black rectangle with alpha 155 to dim the Blackjack panel
            CP_Settings_RectMode(CP_POSITION_CORNER);
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 155));
            CP_Graphics_DrawRect(layout.left, layout.top, layout.width, layout.height);

            //Draw the result popup in the centre of the panel
            CP_Settings_RectMode(CP_POSITION_CENTER);
            CP_Settings_Fill(CP_Color_Create(30, 40, 55, 255));
            //The larger rectangle creates the dark border around the popup
            CP_Graphics_DrawRect(layout.center, layout.popupY, layout.popupWidth + 4.0f, layout.popupHeight + 4.0f);
            CP_Settings_Fill(CP_Color_Create(225, 232, 240, 255));
            CP_Graphics_DrawRect(layout.center, layout.popupY, layout.popupWidth, layout.popupHeight);

            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
            CP_Settings_TextSize(30.0f * layout.textScale);

            if (game.result == BLACKJACK_PLAYER_WIN)
                CP_Font_DrawText("YOU WIN", layout.center, layout.resultY);
            else if (game.result == BLACKJACK_DEALER_WIN)
                CP_Font_DrawText("YOU LOSE", layout.center, layout.resultY);
            else if (game.result == BLACKJACK_DRAW)
                CP_Font_DrawText("DRAW", layout.center, layout.resultY);




        }
        //Draw Start Blackjack before the first round or Play Again after a result
        drawButton(game.playAgainButton, mouseX, mouseY);
    }
    else
    {
        //Show Hit and Stand while a round is active
        drawButton(game.hitButton, mouseX, mouseY);
        drawButton(game.standButton, mouseX, mouseY);
    }
}

//Check the mouse clicks and draw this player's Blackjack panel
static void updateGame(blackjackGame& game, bool leftSide,
    float boardCenterX, float squareSize)
{
    //Get the mouse position
    float mouseX = CP_Input_GetMouseX();
    float mouseY = CP_Input_GetMouseY();
    //Update positions in case the window size changed
    blackjackLayout layout = makeLayout(leftSide, boardCenterX, squareSize);
    setupBlackjackButtons(game, layout, leftSide);
    bool wasActive = game.active; //Remember the round state before checking clicks

    //Check once when the left mouse button is pressed
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
    {
        //Clicking this tab opens or closes only this player's panel
        //! changes true to false or false to true
        if (IsMouseOverButton(mouseX, mouseY, game.tab))
            game.panelOpen = !game.panelOpen;
        //Check the other buttons only when the panel is open
        else if (game.panelOpen)
        {
            //Start Blackjack and Play Again both start a new round
            if (!game.active && IsMouseOverButton(mouseX, mouseY, game.playAgainButton))
                startRound(game);
            //Hit draws another card for the player
            else if (game.active && IsMouseOverButton(mouseX, mouseY, game.hitButton))
                hit(game);
            //Stand lets the dealer finish and compares the totals
            else if (game.active && IsMouseOverButton(mouseX, mouseY, game.standButton))
                stand(game);
        }
    }

    //Refresh the buttons if the click started or ended a round
    if (game.active != wasActive)
        setupBlackjackButtons(game, layout, leftSide);
    //Draw the tab and the panel if it is open
    drawGame(game, layout, mouseX, mouseY);
}

//Load the images and reset Blackjack when entering the chess game
void blackjackInit(bool versusMode)
{
    //Load card images 1 to 10
    for (int i = 0; i < 10; i++)
    {
        if (blackjackCardImages[i] == NULL)
        {
            char path[64];
            sprintf_s(path, 64, "Assets/Blackjack/Blackjack_Card_%d.png", i + 1);
            blackjackCardImages[i] = CP_Image_Load(path); //NULL means the image failed to load
        }
    }
    //Load the card back , try another path if running from the bin folder
    if (blackjackBackImage == NULL)
    {
        blackjackBackImage = CP_Image_Load("Assets/Cards/placeholder1.png");
        if (blackjackBackImage == NULL)
            blackjackBackImage = CP_Image_Load("../../Assets/Cards/placeholder1.png");
    }
    twoPlayerMode = versusMode;   //True for two players , false for single player
    //Clear the old games , active starts false so Start Blackjack is shown
    blackjackPrimary = {};
    blackjackSecondary = {};
    blackjackPrimary.coins = 1;   //Each player starts with one coin
    blackjackSecondary.coins = 1;
    blackjackPrimary.cardLogicPlayerId = 1;   //Primary Blackjack rewards the primary ability hand
    blackjackSecondary.cardLogicPlayerId = 0; //Secondary Blackjack rewards the secondary ability hand
    //Use the current time to start the random number sequence
    srand((unsigned int)time(NULL));
}

//Update Blackjack every frame
void blackjackUpdate(float boardCenterX, float squareSize)
{
    //Primary is on the right in single player and on the left in two player mode
    updateGame(blackjackPrimary, twoPlayerMode, boardCenterX, squareSize);
    //Show the second player's game on the right only in two player mode
    if (twoPlayerMode)
        updateGame(blackjackSecondary, false, boardCenterX, squareSize);
}

//Free the images and clear Blackjack when leaving the chess game
void blackjackExit(void)
{
    for (int i = 0; i < 10; i++)
    {
        if (blackjackCardImages[i] != NULL)
        {
            CP_Image_Free(blackjackCardImages[i]); //Free the loaded card image
            blackjackCardImages[i] = NULL;         //Clear the image slot
        }
    }
    //Free the card back image too
    if (blackjackBackImage != NULL)
    {
        CP_Image_Free(blackjackBackImage);
        blackjackBackImage = NULL;
    }
    //Clear both players' hands , scores and coins
    blackjackPrimary = {};
    blackjackSecondary = {};
}

//Add a coin when a new chess turn starts
void blackjackAddCoin(int turn)
{
    //Turn 0 adds a coin to the primary player
    if (turn == 0)
        blackjackPrimary.coins++;
    //Turn 1 adds a coin to the second player only in two player mode
    //The AI turn in single player does not give a coin
    else if (turn == 1 && twoPlayerMode)
        blackjackSecondary.coins++;
}
