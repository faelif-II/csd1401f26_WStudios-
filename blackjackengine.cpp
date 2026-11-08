#include "blackjackengine.h"
#include "cprocessing.h"
#include "src/Utils/utils.h"
//A Blackjack win calls Card Logic to award an ability card to the correct hand
#include "src/CardLogic/cardlogic.h"
#include <stdio.h>
#include <cstdlib>
#include <ctime>

//Maximum cards in one hand and the full deck size
//A hand stops at 5 cards , the deck still has all 52 cards with 4 copies of each rank
static const int maxHandSize = 5;
static const int deckSize = 52;
static const int maxDrawQueue = maxHandSize * 2 + 1; //10 hand cards and 1 hidden card flip can wait here

//Store which card is waiting for its animation
//This stores an animation request , the actual card rank is already stored in the player or dealer hand
struct blackjackDraw
{
    bool dealerCard; //True goes to the dealer , false goes to the player
    int cardIndex;   //Position of the card in its hand
    //Example , index 0 means the first card , it does not mean the card has a value of 0
    bool revealCard; //True only flips the hidden card , it does not draw a new card
};

//Struct for blackjack game that has the needed variables
struct blackjackGame
{
    bool active;                 //True while a round is active
    bool panelOpen;              //True opens the panel , false closes it
    float panelMovement;         //0 is closed , 1 is fully open
    //panelOpen chooses the direction , panelMovement remembers how far the dropdown has moved
    int coins;                   //Amount of coins this player has
    int cardLogicPlayerId;       //Chooses which player's ability hand gets a win reward
    int playerTotal;             //Total score of the player cards
    int dealerTotal;             //Total score of all dealer cards , including the hidden card
    int playerCards[maxHandSize]; //Player card hand ( max 5 )
    int dealerCards[maxHandSize]; //Dealer card hand ( max 5 )
    int deck[deckSize];           //Array for the full deck
    int nextCard;                //Position of the next card to draw
    int playerCardCount;         //Player hand size , including cards still moving
    int dealerCardCount;         //Dealer hand size , including cards still moving
    //A hand can already contain 2 cards while its visible count is still 0 during the starting animation
    int playerVisibleCount;      //Player cards that have finished moving
    int dealerVisibleCount;      //Dealer cards that have finished moving
    bool dealerRevealed;         //True after the hidden dealer card is flipped
    bool finishAfterDrawing;     //Wait for the cards before showing the result
    blackjackDraw drawQueue[maxDrawQueue]; //Waiting list of card animations
    int drawCount;               //Amount of cards waiting in the queue
    //drawCount includes the animation currently playing at index 0 and all animations waiting after it
    int animationStage;          //0 shrinks the back , 1 opens the front , 2 moves the card
    float cardWidthChange;       //1 is full width , 0 is the thin edge of the card
    float movement;              //0 is the start position , 1 is the hand position
    //The two float values above store progress , 0.5 means half width or halfway to the hand
    BLACKJACK_RESULT result;     //Current Blackjack result
    button tab;                  //Button that opens or closes the panel
    button hitButton;            //Button that draws another card
    button standButton;          //Button that lets the dealer finish drawing
    button playAgainButton;      //Button that starts a round if there is at least one coin
};

//Two structs created for each player , primary & secondary
//Each copy stores its own deck , cards , coins , result and animations so the two panels do not share a round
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
    //game is the actual panel's data because & passes it by reference , the changes stay after this function returns
    //Create four sets of cards 1 to 13
    //0 % 13 = 0 , then + 1 gives Ace
    //12 % 13 = 12 , then + 1 gives King
    //13 % 13 = 0 , so the next set starts at Ace again
    for (int i = 0; i < deckSize; i++)
        game.deck[i] = (i % 13) + 1;

    //Swap a random card with the last card , then move backwards
    //i + 1 is needed because array positions include 0 , at i = 51 we need 52 choices from 0 to 51
    //After swapping position i , leave it alone and shuffle only the earlier positions on the next loop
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
    //{} starts every counter at 0 , rank 10 and ranks J , Q , K have separate counters even though all score 10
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
    //If nextCard is 4 , return deck[4] first then change nextCard to 5 so that position cannot be drawn again this round
    return game.deck[game.nextCard++];
}


//Calculate the score after every draw
static int calculateTotal(const int cards[maxHandSize], int cardCount)
{
    //const means this function reads the cards without changing them , cardCount says how many slots contain cards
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
    //Example , A + 7 starts as 8 then becomes 18 , A + 7 + 9 stays 17 because adding 10 would make 27
    //Only one Ace can be 11 at a time because two Aces worth 11 would already total 22
    if (hasAce && total + 10 <= 21)
        total += 10;

    return total;
}


//Show the score of the dealer cards that are revealed
static int calculateShownDealerTotal(const blackjackGame& game)
{
    //Make a temporary list of face up cards , the hidden first card must not give away points in the displayed score
    int shownCards[maxHandSize] = {}; //Array of the dealer face up cards
    int shownCount = 0;     //How many cards are revealed

    //Only check cards that have reached the dealer hand
    for (int i = 0; i < game.dealerVisibleCount; i++)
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
    //The caller provides space for 31 visible characters and the ending '\0'
    //sprintf_s writes the card label into that space , CP_Font_DrawText later draws the label on screen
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
    if (cardWidth <= 0.0f) return; //Nothing to draw at the thin edge of the flip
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
        float textSize = cardHeight * 0.34f;
        if (textSize > cardWidth * 0.65f) textSize = cardWidth * 0.65f;
        CP_Settings_TextSize(textSize); //Make the card name smaller while the card flips
        char text[32];
        formatCard(card, text);
        CP_Font_DrawText(text, x, y);
    }
}

//Draw the card back for the hidden dealer card and the deck
static void drawCardBack(float x, float y, float cardWidth, float cardHeight)
{
    if (cardWidth <= 0.0f) return; //Nothing to draw at the thin edge of the flip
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
    float cardWidth, deckWidth;             //Card and deck widths before fitting the hand
    float dealerTitleY, dealerCardsY, deckY, playerTitleY, playerCardsY; //Card and title positions
    float totalsY, coinsY, resultY, buttonY, buttonHeight, textScale;    //Text and button sizes
    float popupWidth, popupHeight, popupY; //Result popup size and position
};

//Calculate the panel size and positions from the window size
static blackjackLayout makeLayout(bool leftSide,
    float boardCenterX, float squareSize)
{
    blackjackLayout layout = {};
    //The examples here use a 1920 x 1080 window , other sizes scale with the same calculation
    //Spacing percentages and size limits are chosen to arrange the panel on the screen
    //Leave 2% of the window width at the side , minimum 10 pixels
    //If the screen size is reduced and the margin ever decreases to less than 10 , hard set it to remain 10
    //1920 / 38.4 = 50 , so dividing the width by 50 gives a 38.4 pixel margin at this size
    float margin = CP_System_GetWindowWidth() / 50.0f; //Value evealuated at default screen size is 38.4
    if (margin < 10.0f) margin = 10.0f;
    //Based on the size of the screen if the gap from the board is more than 24 hard set to to 24
    //Vice versa for if it is below 12 hard set to 12
    //0.015 is 1.5% of the window width , 1920 x 0.015 = 28.8 then the limit reduces it to 24
    float gapFromBoard = CP_System_GetWindowWidth() * 0.015f; //Value evaluated at default screen size is 28.8
    if (gapFromBoard < 12.0f) gapFromBoard = 12.0f;
    if (gapFromBoard > 24.0f) gapFromBoard = 24.0f;

    //Four squares to each side of the centre gives the chess board edges
    //The board has 8 columns , 8 / 2 = 4 squares from the centre to either edge
    float boardLeft = boardCenterX - 4.0f * squareSize;
    float boardRight = boardCenterX + 4.0f * squareSize;

    //Set the left edge of this panel
    //Left panel starts at the window margin
    //Right panel starts after the chess board , leaving a gap
    layout.left = leftSide ? margin : boardRight + gapFromBoard;

    //Set the right edge of this panel
    //Left panel ends before the chess board , leaving a gap
    //Right panel ends before the window edge , leaving a margin
    float panelRight = leftSide ? boardLeft - gapFromBoard : CP_System_GetWindowWidth() - margin;

    //Calculate the panel width by subtracting its left edge from its right edge
    //Example , left edge at 40 and right edge at 440 gives 440 - 40 = 400 pixels wide
    layout.width = panelRight - layout.left;

    //Keep a minimum panel width if the window is small
    //The panel may overlap the board when there is not enough space
    //If it is in two player mode the width be in 140 else it will be 220
    //140 and 220 are chosen minimum widths , two player mode needs room for a panel on each side
    float minimumWidth = twoPlayerMode ? 140.0f : 220.0f;
    //In case the current layout width less than the suppoused minimum width , set the layout width to the value of the minimum width
    if (layout.width < minimumWidth)
    {
        layout.width = minimumWidth;
        //If left side is true layout left size will be the margin else it will be the total window width minus the margin and the minimum width
        //Subtracting the panel width from its right edge gives the left edge of the right panel
        layout.left = leftSide ? margin : CP_System_GetWindowWidth() - margin - minimumWidth;
    }
    //Start at the left edge then move halfway across the width , x 40 + width 400 / 2 = centre x 240
    layout.center = layout.left + layout.width / 2.0f; //Centre of the panel
    //Leave space above the panel for the Blackjack tab
    //0.07 places the panel 7% down the window , 1080 x 0.07 = 75.6 pixels from the top
    layout.top = CP_System_GetWindowHeight() * 0.07f; // Exact value evaluates to 75.6
    //Panel height = window height - top space - bottom space
    //54 comes from 1080 / 20 , so window height / 54 leaves a 20 pixel gap at a height of 1080
    //At this size the panel height is 1080 - 75.6 - 20 = 984.4 pixels
    layout.height = CP_System_GetWindowHeight() - layout.top - (CP_System_GetWindowHeight() / 54.0f); //Leave space below the panel

    //Set the card size from the window width and height
    //drawHand makes the cards smaller if the hand needs more room
    //16 comes from 1920 / 120 , so the starting card width is 120 pixels at this size
    layout.cardWidth = CP_System_GetWindowWidth() / 16.0f;
    //8 comes from 1080 / 135 , use the smaller width so a short window also reduces the cards
    if (layout.cardWidth > CP_System_GetWindowHeight() / 8.0f)
        layout.cardWidth = CP_System_GetWindowHeight() / 8.0f;

    //Use the same deck size for the deck image and the moving card
    //24 comes from 1920 / 80 , so the deck starts at 80 pixels wide
    layout.deckWidth = CP_System_GetWindowWidth() / 24.0f;
    //12 comes from 1080 / 90 , this adds a height based limit of 90 pixels at this size
    if (layout.deckWidth > CP_System_GetWindowHeight() / 12.0f)
        layout.deckWidth = CP_System_GetWindowHeight() / 12.0f;
    //85 is a chosen maximum width so the deck does not keep growing on larger windows
    if (layout.deckWidth > 85.0f) layout.deckWidth = 85.0f;

    //Set each row from the window height
    //Dealer at the top , deck in the middle , player below the deck
    //Y starts at 0 at the top , a larger percentage places the row further down
    //11% gives 118.8 pixels , chosen for the dealer title above the cards
    layout.dealerTitleY = CP_System_GetWindowHeight() * 0.11f;
    //22% gives 237.6 pixels , this is the centre of the dealer card row
    layout.dealerCardsY = CP_System_GetWindowHeight() * 0.22f;
    //36% gives 388.8 pixels , chosen to place the deck between the two hands
    layout.deckY = CP_System_GetWindowHeight() * 0.36f;
    //46% gives 496.8 pixels , chosen for the player title below the deck
    layout.playerTitleY = CP_System_GetWindowHeight() * 0.46f;
    //57% gives 615.6 pixels , this is the centre of the player card row
    layout.playerCardsY = CP_System_GetWindowHeight() * 0.57f;
    //71% gives 766.8 pixels , this stored position is currently unused because scores are beside the titles
    layout.totalsY = CP_System_GetWindowHeight() * 0.71f;
    //43% gives 464.4 pixels , chosen to show the coins below the deck and above the player title
    layout.coinsY = CP_System_GetWindowHeight() * 0.43f;
    //18 comes from 1080 / 60 , so the buttons are 60 pixels high at this size
    layout.buttonHeight = CP_System_GetWindowHeight() / 18.0f; //Button height follows the window height
    if (layout.buttonHeight > 60.0f) layout.buttonHeight = 60.0f;
    //Place the button near the bottom , x and y refer to its centre
    //Subtract the panel's bottom gap , the space inside the panel , then half the button height
    //1080 / 54 = 20 pixel bottom gap , 1080 / 60 = 18 pixel space above the panel bottom
    //At this size the button centre is 1080 - 20 - 18 - 30 = y 1012
    layout.buttonY = CP_System_GetWindowHeight() - CP_System_GetWindowHeight() / 54.0f
        - CP_System_GetWindowHeight() / 60.0f - layout.buttonHeight / 2.0f;
    //Set the result popup size
    //Dividing by 5 uses 20% of the window width , 1920 / 5 = 384 then the chosen limit reduces it to 360
    layout.popupWidth = CP_System_GetWindowWidth() / 5.0f;
    if (layout.popupWidth > 360.0f) layout.popupWidth = 360.0f;
    //Keep the popup inside its panel
    //1920 / 40 = 48 pixels of total side space , leaving 24 pixels on each side of a centred popup
    float popupRoom = layout.width - CP_System_GetWindowWidth() / 40.0f;
    if (layout.popupWidth > popupRoom) layout.popupWidth = popupRoom;
    //Dividing by 5.5 uses about 18% of the window height , 1080 / 5.5 is about 196.4 pixels
    layout.popupHeight = CP_System_GetWindowHeight() / 5.5f;
    //Keep enough height for the result and button , maximum 190 pixels
    //The extra 90 pixels are chosen space for the text and gaps around the button
    if (layout.popupHeight < layout.buttonHeight + 90.0f) layout.popupHeight = layout.buttonHeight + 90.0f;
    if (layout.popupHeight > 190.0f) layout.popupHeight = 190.0f;
    //Panel centre Y = panel top + panel height / 2
    //Using height = window height - top space - bottom gap gives the same calculation written below
    //At this size 1080 / 2 + (75.6 - 20) / 2 = y 567.8
    layout.popupY = CP_System_GetWindowHeight() / 2.0f
        + (layout.top - CP_System_GetWindowHeight() / 54.0f) / 2.0f;
    //25 comes from 1080 / 43.2 , moving the result text 43.2 pixels above the popup centre at this size
    float resultOffset = CP_System_GetWindowHeight() / 25.0f;
    //Limit the offset to a quarter of the popup height so the text stays within the popup
    if (resultOffset > layout.popupHeight / 4.0f) resultOffset = layout.popupHeight / 4.0f;
    layout.resultY = layout.popupY - resultOffset; //Text above the popup centre
    //Scale the text from the window size , maximum 1.3 times its normal size
    //1920 and 1080 are the reference size , dividing by them gives a scale of 1 at that size
    layout.textScale = CP_System_GetWindowWidth() / 1920.0f;
    //Use the smaller width or height scale so the text also shrinks when only one side of the window gets smaller
    if (layout.textScale > CP_System_GetWindowHeight() / 1080.0f)
        layout.textScale = CP_System_GetWindowHeight() / 1080.0f;
    //1.3 is the chosen maximum scale , it allows text up to 30% larger than the reference size
    if (layout.textScale > 1.3f) layout.textScale = 1.3f;
    return layout;
}

//Set the button positions and sizes for drawing and checking clicks
static void setupBlackjackButtons(blackjackGame& game, const blackjackLayout& layout, bool leftSide)
{
    //Examples here also use a 1920 x 1080 window before any size limits are applied
    //12 comes from 1920 / 160 , so the Blackjack tab starts at 160 pixels wide
    float tabWidth = CP_System_GetWindowWidth() / 12.0f; //Tab width follows the window width
    //180 is the chosen maximum width , the next check also keeps the tab within its panel
    if (tabWidth > 180.0f) tabWidth = 180.0f;
    if (tabWidth > layout.width) tabWidth = layout.width;
    //Place the tab at the left or right edge of its panel
    //Add or subtract half the width because the tab uses centre coordinates
    //A 160 pixel tab has its centre 80 pixels from the chosen panel edge
    float tabX = leftSide ? layout.left + tabWidth / 2.0f : layout.left + layout.width - tabWidth / 2.0f;
    float tabHeight = layout.buttonHeight;
    //Join the bottom of the tab to the top of the panel
    //Use the same grey for the normal colour , hover colour and panel
    //At a height of 60 , placing the tab centre 30 pixels above the panel makes its bottom touch the panel top
    game.tab = { "BLACKJACK", tabX, layout.top - tabHeight / 2.0f,
        tabWidth, tabHeight, CP_Color_Create(190, 200, 210, 255), CP_Color_Create(190, 200, 210, 255) };

    //100 comes from 1920 / 19.2 , giving 19.2 pixels of space beside and between the buttons
    float buttonPadding = CP_System_GetWindowWidth() / 100.0f; //Space beside and between the buttons
    if (buttonPadding > 24.0f) buttonPadding = 24.0f;
    //Set the button width from the window width
    //10 uses 10% of the window width , 1920 / 10 = 192 pixels before the 200 pixel limit
    float buttonWidth = CP_System_GetWindowWidth() / 10.0f;
    if (buttonWidth > 200.0f) buttonWidth = 200.0f;
    //Make the buttons smaller if they do not fit beside each other
    //There are 3 spaces , left side , between the buttons , and right side
    //Subtract those spaces then divide the remaining width equally between 2 buttons
    float buttonRoom = (layout.width - 3.0f * buttonPadding) / 2.0f;
    if (buttonWidth > buttonRoom) buttonWidth = buttonRoom;
    //Place Hit and Stand at equal distances from the panel centre
    //Move each button centre by half a button width plus half the gap to leave the gap between them
    float hitX = layout.center - (buttonWidth + buttonPadding) / 2.0f;
    float standX = layout.center + (buttonWidth + buttonPadding) / 2.0f;
    game.hitButton = { "HIT", hitX, layout.buttonY, buttonWidth, layout.buttonHeight,
        CP_Color_Create(70, 150, 70, 255), CP_Color_Create(100, 190, 100, 255) };
    game.standButton = { "STAND", standX, layout.buttonY, buttonWidth, layout.buttonHeight,
        CP_Color_Create(170, 70, 70, 255), CP_Color_Create(220, 90, 90, 255) };
    //9 uses about 11% of the window width , 1920 / 9 is about 213.3 pixels before the 220 pixel limit
    float startWidth = CP_System_GetWindowWidth() / 9.0f; //Width for Start Blackjack and Play Again
    if (startWidth > 220.0f) startWidth = 220.0f;
    //Subtract one padding space on each side so the button fits inside the popup
    float startRoom = layout.popupWidth - 2.0f * buttonPadding;
    if (startWidth > startRoom) startWidth = startRoom;
    //Start Blackjack is at the bottom , Play Again is inside the result popup
    //26 gives 1080 / 26 = about 41.5 pixels , chosen to place Play Again below the popup centre
    float playAgainOffset = CP_System_GetWindowHeight() / 26.0f;
    //Keep the Play Again button inside the popup on bigger screens
    //Available distance from the popup centre = half popup height - half button height - bottom padding
    //135 comes from 1080 / 8 , leaving 8 pixels between the button bottom and the popup bottom at this size
    float popupButtonRoom = layout.popupHeight / 2.0f - layout.buttonHeight / 2.0f - CP_System_GetWindowHeight() / 135.0f;
    if (playAgainOffset > popupButtonRoom) playAgainOffset = popupButtonRoom;
    //Before the first round use the bottom button position , after a result use the position below the popup centre
    float startY = game.result == BLACKJACK_ACTIVE ? layout.buttonY : layout.popupY + playAgainOffset;
    game.playAgainButton = { game.result == BLACKJACK_ACTIVE ? "START BLACKJACK" : "PLAY AGAIN",
        layout.center, startY, startWidth, layout.buttonHeight,
        CP_Color_Create(70, 100, 170, 255), CP_Color_Create(100, 130, 210, 255) };
}

//Compare the scores and end the round
static void finishRound(blackjackGame& game)
{
    //Player loses if their total is above 21
    //Check the player bust first , a busted player loses even if the dealer's total is also above 21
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
    //The saved ID belongs to this panel , the chess turn only chooses animation or instant delivery in Card Logic
    //Only a win calls the reward function below , losing or drawing does not award an ability card
    if (game.result == BLACKJACK_PLAYER_WIN)
        card_logic_award_blackjack_win(game.cardLogicPlayerId);

    //Stop Hit and Stand , the result stays on screen
    //Keep the totals and cards for the final score popup , Play Again replaces them when the player starts another round
    game.active = false;
    //After the round ends the first dealer card can be shown and included in the final displayed total
    game.dealerRevealed = true;
    //Clear the request to finish so another update cannot award the same result again through updateDrawing
    game.finishAfterDrawing = false;
}

//Add one card to this player's animation queue
//game is this player's stored game , the & lets this function update the original game
//revealCard starts as false unless the caller passes true to only flip the existing dealer card
static void startDraw(blackjackGame& game, bool dealerCard, int cardIndex, bool revealCard = false)
{
    if (game.drawCount >= maxDrawQueue) return; //Do nothing if the queue is full

    //Start from the back of the card if no other card is moving
    //Only reset when the queue is empty , adding a second request must not restart the first animation
    if (game.drawCount == 0) {
        game.animationStage = 0;    //Start with the back of the card
        game.cardWidthChange = 1.0f; //Start at full width
        game.movement = 0.0f;       //Start at the deck position
    }

    //Save the hand , card position and whether this is only a hidden card flip
    //If drawCount is 2 , index 2 is the next free slot because indexes 0 and 1 are already in use
    game.drawQueue[game.drawCount] = { dealerCard, cardIndex, revealCard };
    game.drawCount++; //One more animation is waiting
}

//Remove the finished animation and move the next card to the front
static void updateQueue(blackjackGame& game)
{
    //Move each waiting card forward by one position
    //The finished request at index 0 is replaced by index 1 , then index 1 is replaced by index 2 etc
    //Stop before the last request because i + 1 must still be a valid position in the waiting list
    for (int i = 0; i < game.drawCount - 1; i++) {
        game.drawQueue[i] = game.drawQueue[i + 1];
    }
    game.drawCount--; //One less animation is waiting
    //The old last slot is ignored now because drawCount says how many requests are still in use
    //Reset the flip and movement for the next card
    game.animationStage = 0;
    game.cardWidthChange = 1.0f;
    game.movement = 0.0f;
}

//Start a round for this player
static void startRound(blackjackGame& game)
{
    //Wait if there are no coins , a round is active or a card is moving
    //|| means any one of these conditions is enough to stop this start request
    if (game.coins <= 0 || game.active || game.drawCount > 0)
        return;

    shuffleDeck(game); //Create and shuffle this player's deck
    if (!deckHasOnlyFourOfEachRank(game))
        return; //Do not spend a coin if the deck is invalid

    game.coins--;                    //Spend one coin
    game.active = true;              //Allow Hit and Stand
    game.result = BLACKJACK_ACTIVE;  //Clear the old result
    //active controls whether a round is running , result stores its outcome , these are two separate pieces of state
    game.playerCardCount = 2;        //Player starts with two cards
    game.dealerCardCount = 2;        //Dealer starts with two cards
    //The cards are assigned below immediately , these visible counts increase only when each card arrives
    game.playerVisibleCount = 0;     //Show each card only after it reaches the hand
    game.dealerVisibleCount = 0;
    game.dealerRevealed = false;     //Keep the first dealer card face down
    game.finishAfterDrawing = false;
    //Give the player two cards from the shuffled deck
    game.playerCards[0] = drawCard(game);
    game.playerCards[1] = drawCard(game);
    //Give the dealer the next two cards from the same deck
    game.dealerCards[0] = drawCard(game);
    game.dealerCards[1] = drawCard(game);
    //Calculate both totals with Ace and face card values
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount);
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount);

    //False goes to the player , true goes to the dealer
    //0 is their first card and 1 is their second card
    //Play these four animations one after another
    //These calls add requests to the list , updateDrawing plays the first request each frame until it finishes
    startDraw(game, false, 0);
    startDraw(game, true, 0);
    startDraw(game, false, 1);
    startDraw(game, true, 1);
}

//Draw one dealer card and update the dealer total
static void dealerDrawCard(blackjackGame& game)
{
    int dealerCard = drawCard(game);
    game.dealerCards[game.dealerCardCount] = dealerCard; //Store the new card
    game.dealerCardCount++; //Increase the dealer hand size
    game.dealerTotal = calculateTotal(game.dealerCards, game.dealerCardCount);
    startDraw(game, true, game.dealerCardCount - 1); //Count minus 1 gives the new card's array position
}

//Draw a card when the player clicks Hit
static void hit(blackjackGame& game)
{
    //Wait if the round ended , a card is moving or the player already has 5 cards
    if (!game.active || game.drawCount > 0 || game.playerCardCount >= maxHandSize)
        return;

    int newCard = drawCard(game); //Take the next card from the deck
    //Store the card in the next empty slot , then increase the count
    game.playerCards[game.playerCardCount++] = newCard;
    //Recalculate the total because an Ace may change from 11 to 1
    game.playerTotal = calculateTotal(game.playerCards, game.playerCardCount);
    startDraw(game, false, game.playerCardCount - 1); //Animate the new player card

    //Wait for the player card to land before showing the loss
    if (game.playerTotal > 21)
    {
        game.finishAfterDrawing = true; //Show You Lose after the card reaches the hand
    }
}

//Finish drawing dealer cards when the player clicks Stand
static void stand(blackjackGame& game)
{
    //Wait for the current card animation before accepting Stand
    if (!game.active || game.drawCount > 0)
        return;

    //Flip the hidden dealer card in its hand before drawing more cards
    //The last true asks for a flip only , it uses dealerCards[0] instead of taking another card from the deck
    if (!game.dealerRevealed)
        startDraw(game, true, 0, true); //Dealer hand , first card , flip only

    //Dealer keeps drawing until reaching 20 or the hand is full
    //This loop decides all dealer draws immediately , each draw adds an animation that plays later in order
    //Dealer will stand once hand size reaches 5 following the 5-card charlie rule , to limit the time taken to play blackjackF
    //Here 5 cards only stops more draws , finishRound still compares the scores instead of awarding an automatic five card win
    while (game.dealerTotal < 20 && game.dealerCardCount < maxHandSize)
        dealerDrawCard(game);
    //Show the result after the dealer cards have finished moving
    game.finishAfterDrawing = true;
    if (game.drawCount == 0) finishRound(game);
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

//Calculate where each card belongs , like Layout in Card Logic
static float layoutHand(float x[maxHandSize], int cardCount, const blackjackLayout& layout)
{
    if (cardCount == 0) return 0.0f;

    //At a width of 1920 , 1920 / 160 = 12 pixels between cards and 1920 / 80 = 24 pixels at each side
    float gap = CP_System_GetWindowWidth() / 160.0f; //Space between the cards
    float sidePadding = CP_System_GetWindowWidth() / 80.0f; //Space at each side of the hand
    float cardWidth = layout.cardWidth;     //Start with the normal card width

    //Subtract the side spaces and gaps , then divide by the amount of cards
    //Two cards have one gap , five cards have four gaps
    //For a 400 pixel panel and 5 cards , (400 - 2 x 24 - 4 x 12) / 5 = 60.8 pixels per card
    float roomPerCard = (layout.width - 2.0f * sidePadding - (cardCount - 1) * gap) / cardCount;
    if (cardWidth > roomPerCard)
        cardWidth = roomPerCard; //Reduce the width so all cards fit inside the panel

    //Total row width = width of all cards + width of all gaps between them
    float rowWidth = cardCount * cardWidth + (cardCount - 1) * gap;
    //Find the centre position of the first card in the row
    //Centre minus half the row gives its left edge , adding half a card gives the first card's centre
    float firstCardX = layout.center - rowWidth / 2.0f + cardWidth / 2.0f;

    //Each new card moves right by one card width and one gap
    //For 60.8 pixel cards and a 12 pixel gap , each card centre is 72.8 pixels after the previous one
    for (int i = 0; i < cardCount; i++)
    {
        x[i] = firstCardX + i * (cardWidth + gap);
    }
    return cardWidth; //Use the same size for the moving card and the cards in the hand
}

//Draw the cards that have reached the hand
static void drawHand(const int cards[maxHandSize], int cardCount, const blackjackLayout& layout, float y,
    bool hideFirstCard, bool drawingCard, bool revealingCard)
{
    if (cardCount == 0) return;

    float x[maxHandSize] = {};
    int layoutCount = cardCount;
    //Example , if 2 cards have arrived and 1 is moving , arrange space for 3 but only draw the 2 arrived cards here
    if (drawingCard) layoutCount++; //Leave a space for the card moving into this hand
    float cardWidth = layoutHand(x, layoutCount, layout);
    //1.4 makes the card taller than its width , a 100 pixel wide card is 140 pixels high
    float cardHeight = cardWidth * 1.4f;

    for (int i = 0; i < cardCount; i++)
    {
        //continue skips drawing this one card , the loop still draws the remaining cards
        //The flipping first dealer card is drawn separately so a face down copy does not stay behind it
        if (revealingCard && i == 0) continue; //drawDrawing draws this card so it is not drawn twice
        //Hide the first dealer card while the round is active
        if (hideFirstCard && i == 0)
            drawCardBack(x[i], y, cardWidth, cardHeight);
        else
            drawPlayingCard(cards[i], x[i], y, cardWidth, cardHeight);
    }
}

//Update the flip and movement , like Drawing_Anim in Animation
//Return 1 when finished , return 0 if another frame is needed
//This function changes the animation numbers , drawDrawing uses those numbers to draw the card
//Stage 0 shrinks the back , stage 1 expands the front , stage 2 moves the card into its hand
static int drawingAnim(blackjackGame& game, const blackjackLayout& layout)
{
    blackjackDraw current = game.drawQueue[0]; //Animate the first card in the waiting list
    //At 60 frames per second , dt is about 1 / 60 = 0.0167 seconds
    float dt = CP_System_GetDt(); //Time since the last frame
    //Movement goes from 0 to 1 , adding 2 per second reaches 1 in 1 / 2 = 0.5 seconds
    //This is only the travel time , the flip takes extra time before the card starts travelling
    float movespeed = 2.0f * dt; //Move from the deck to the hand in about half a second
    //500 is a chosen width change of 500 pixels per second , at 60 frames per second this is about 8.33 pixels per frame
    float flipspeed = 500.0f * dt; //Amount of card width to change this frame
    float cardWidth = layout.deckWidth;

    if (current.revealCard) { //The hidden card uses its hand size instead of the deck image size
        float x[maxHandSize] = {};
        //layoutHand also returns the fitted card width , only that width is needed here for the flip speed
        cardWidth = layoutHand(x, game.dealerVisibleCount, layout);
    }

    //The first dealer card moves face down instead of flipping at the deck
    //All 3 conditions must be true , dealer card , first position , and not the later Stand reveal
    //Skip straight to stage 2 so its front stays hidden during the starting deal
    if (current.dealerCard && current.cardIndex == 0 && !current.revealCard)
        game.animationStage = 2;

    if (game.animationStage == 0) { //Step 0 is the back card becoming thinner
        //Divide by the card width because cardWidthChange uses 0 to 1
        //For an 80 pixel card , 8.33 / 80 is about 0.104 , so this frame removes about 10.4% of its width
        //Width progress decreases from 1 towards 0 while drawDrawing keeps the height unchanged
        game.cardWidthChange -= flipspeed / cardWidth;
        if (game.cardWidthChange <= 0.0f) {
            //A long frame could take the value below 0 , setting it to 0 prevents a negative drawing width
            game.cardWidthChange = 0.0f; //Stop at the thin edge of the card
            game.animationStage = 1; //Show the front next
        }
    }
    else if (game.animationStage == 1) { //Step 1 is the front card expanding
        //Now drawDrawing shows the front , increasing the same multiplier opens it from 0 back to full width
        game.cardWidthChange += flipspeed / cardWidth; //Make the front wider each frame
        if (game.cardWidthChange >= 1.0f) {
            //Stop at exactly 1 so the card cannot expand past its intended width
            game.cardWidthChange = 1.0f; //Stop at full width
            game.animationStage = 2; //Move to the hand next
            //The Stand reveal is already in the dealer hand , finishing the flip is enough to complete this request
            if (current.revealCard) return 1; //The hidden card only needs to flip , not move
        }
    }
    else if (game.animationStage == 2) { //Step 2 moves the card into its hand
        //At 60 frames per second add about 0.0333 each frame , after about 30 frames the card reaches its hand
        game.movement += movespeed;
        if (game.movement >= 1.0f) {
            game.movement = 1.0f; //Stop at the hand position
            //Returning 1 tells updateDrawing that this request is finished
            return 1;
        }
    }
    //Returning 0 keeps this request at the front of the queue for the next frame
    return 0;
}

//Finish one animation before starting the next card in the queue
static void updateDrawing(blackjackGame& game, const blackjackLayout& layout)
{
    if (game.drawCount == 0) return; //No cards are waiting

    //drawingAnim returns 1 when done , so this if runs only when the current animation finishes
    if (drawingAnim(game, layout)) {
        //Only show the new card in the hand after its animation finishes
        //A reveal uses an existing card , so only change dealerRevealed and do not increase the hand count
        if (game.drawQueue[0].revealCard)
            game.dealerRevealed = true; //The dealer score can now include the first card
        else if (game.drawQueue[0].dealerCard)
            game.dealerVisibleCount++;
        else
            game.playerVisibleCount++;

        //Increasing a visible count lets drawHand draw the arrived card in its normal position from this frame onward
        updateQueue(game); //Remove the finished animation
        //Both conditions must be true , no animations left and the round has been asked to finish
        if (game.drawCount == 0 && game.finishAfterDrawing)
            finishRound(game); //Show the result only after the last card has landed
    }
}

//Draw the card that is currently flipping or moving
static void drawDrawing(const blackjackGame& game, const blackjackLayout& layout)
{
    if (game.drawCount == 0) return;

    blackjackDraw current = game.drawQueue[0]; //Get the card that is currently moving
    //Use the count of arrived cards from whichever hand this request belongs to
    int handSize = current.dealerCard ? game.dealerVisibleCount : game.playerVisibleCount;
    //A new card needs one extra slot , a hidden card reveal reuses the first slot already in the dealer hand
    if (!current.revealCard) handSize++; //Include the space for the new card
    float x[maxHandSize] = {};
    float handWidth = layoutHand(x, handSize, layout); //Use the same card positions as drawHand
    //Screen Y increases downwards , the dealer row is above the deck and the player row is below it
    float targetY = current.dealerCard ? layout.dealerCardsY : layout.playerCardsY; //Dealer goes up , player goes down
    //New cards start at the deck in the middle of the panel
    float fromX = layout.center;
    float fromY = layout.deckY;
    float fromWidth = layout.deckWidth;

    if (current.revealCard) { //Flip the hidden dealer card where it is
        //Use the first dealer card's position and size as the starting point instead of using the deck
        fromX = x[0];
        fromY = layout.dealerCardsY;
        fromWidth = handWidth;
    }

    float fly_x = fromX;
    float fly_y = fromY;
    //An 80 pixel starting width x 0.5 gives a 40 pixel wide card , multiplying by 0 makes it a thin edge
    float cardWidth = fromWidth * game.cardWidthChange; //Make the card thinner or wider during the flip
    //Only the width changes during a flip , keeping the height the same makes it look like the card is turning
    float cardHeight = fromWidth * 1.4f; //Keep the height the same while flipping

    if (game.animationStage == 2) {
        //Lerp finds a position between the deck and the hand
        //movement 0 stays at the deck , movement 1 reaches the hand
        //The calculation is start + (target - start) x movement
        //Example , dealer Y moves from 400 to 200 , at 0.5 it is 400 + (200 - 400) x 0.5 = 300
        //For player Y from 400 to 600 , the same 0.5 gives 500 so it moves down instead
        fly_x = CP_Math_LerpFloat(fromX, x[current.cardIndex], game.movement);
        fly_y = CP_Math_LerpFloat(fromY, targetY, game.movement);
        //The same progress also changes the card size , at 0.5 it is halfway between deck width and hand width
        cardWidth = CP_Math_LerpFloat(fromWidth, handWidth, game.movement); //Change from the deck size to the hand size
        cardHeight = cardWidth * 1.4f;
    }

    //The first dealer card keeps its back showing until Stand
    //revealCard is true during the Stand flip , so that request is allowed to show the front after stage 0
    bool hiddenCard = current.dealerCard && current.cardIndex == 0 && !current.revealCard;
    //Draw the back while shrinking or while dealing the hidden card , all other stages use the front
    if (game.animationStage == 0 || hiddenCard)
        drawCardBack(fly_x, fly_y, cardWidth, cardHeight);
    else {
        //Read the rank from the correct hand , the request stores its array position rather than a second copy of the rank
        int card = current.dealerCard ? game.dealerCards[current.cardIndex] : game.playerCards[current.cardIndex];
        drawPlayingCard(card, fly_x, fly_y, cardWidth, cardHeight);
    }
}

//Draw a box around a card title and hand
static void drawHandBox(const blackjackLayout& layout, float titleY, float cardsY)
{
    //At 1920 x 1080 , width / 160 leaves 12 pixels at the left and height / 50 leaves 21.6 pixels above the title
    float boxX = layout.left + CP_System_GetWindowWidth() / 160.0f; //Leave space at the panel sides
    float boxY = titleY - CP_System_GetWindowHeight() / 50.0f; //Leave space above the title
    //Width / 80 is 24 pixels at this size , subtracting it leaves the same 12 pixel space on both sides
    float boxWidth = layout.width - CP_System_GetWindowWidth() / 80.0f;
    //Card height is width x 1.4 , half the height is width x 0.7 because the card Y is its centre
    //Add that half height to reach the card bottom , then add 2 scaled pixels of space for the box
    float boxBottom = cardsY + layout.cardWidth * 0.7f + 2.0f * layout.textScale;
    //Bottom edge minus top edge gives the box height
    float boxHeight = boxBottom - boxY;

    //NoFill draws only the outline , so the cards stay visible
    CP_Settings_RectMode(CP_POSITION_CORNER);
    CP_Settings_NoFill();
    CP_Settings_Stroke(CP_Color_Create(45, 55, 65, 255));
    CP_Settings_StrokeWeight(2.0f * layout.textScale);
    CP_Graphics_DrawRect(boxX, boxY, boxWidth, boxHeight);
    CP_Settings_NoStroke();
}

//Move the panel down when opening and back up when closing
static void panelAnim(blackjackGame& game)
{
    //Multiply by dt so the panel takes the same time at different frame rates
    //At 60 frames per second , 2 x (1 / 60) is about 0.0333 progress per frame
    //Progress only needs to travel from 0 to 1 , so 2 progress per second takes about 0.5 seconds
    float panelspeed = 2.0f * CP_System_GetDt(); //Half a second to open or close the panel

    //panelOpen is the requested direction , panelMovement is how far the animation has actually reached
    //Opening adds progress , closing subtracts it from the current value so clicking midway can reverse the dropdown
    if (game.panelOpen)
        game.panelMovement += panelspeed; //Increase the panel height
    else
        game.panelMovement -= panelspeed; //Decrease the panel height

    //Keep the movement between fully closed and fully open
    //A frame can overshoot an end point , these checks stop the value going above 1 or below 0
    if (game.panelMovement > 1.0f) game.panelMovement = 1.0f;
    if (game.panelMovement < 0.0f) game.panelMovement = 0.0f;
}

//Draw the tab and panel as one shape so there is no line between them
static void drawPanel(blackjackGame& game, const blackjackLayout& layout, float mouseX, float mouseY)
{
    //Use one black outline around the tab and the panel
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    //540 comes from 1080 / 2 , giving a 2 pixel outline at a window height of 1080
    CP_Settings_StrokeWeight(CP_System_GetWindowHeight() / 540.0f);
    if (game.panelMovement <= 0.0f) {
        drawButton(game.tab, mouseX, mouseY); //Only show the tab when the panel is closed
        CP_Settings_NoStroke();
        return;
    }

    //Find the tab edges from its centre position
    //Subtract half the size to reach the left or top edge , add half the width to reach the right edge
    float tabLeft = game.tab.x - game.tab.width / 2.0f;
    float tabRight = game.tab.x + game.tab.width / 2.0f;
    float tabTop = game.tab.y - game.tab.height / 2.0f;
    //Movement 0 gives no panel height , movement 1 gives the full height
    //Example , a full height of 800 and movement of 0.5 gives a panel height of 400
    //Only the drawn panel height changes during the dropdown , the top edge stays at layout.top
    float panelHeight = CP_Math_LerpFloat(0.0f, layout.height, game.panelMovement);
    float panelRight = layout.left + layout.width;
    float panelBottom = layout.top + panelHeight;

    //Join these points to draw one shape instead of two separate rectangles
    CP_Settings_Fill(game.tab.baseColor); //Use the same colour for both parts
    CP_Graphics_BeginShape();
    CP_Graphics_AddVertex(layout.left, layout.top); //Panel top left
    CP_Graphics_AddVertex(tabLeft, layout.top); //Tab bottom left
    CP_Graphics_AddVertex(tabLeft, tabTop); //Tab top left
    CP_Graphics_AddVertex(tabRight, tabTop); //Tab top right
    CP_Graphics_AddVertex(tabRight, layout.top); //Tab bottom right
    CP_Graphics_AddVertex(panelRight, layout.top); //Panel top right
    CP_Graphics_AddVertex(panelRight, panelBottom); //Panel bottom right
    CP_Graphics_AddVertex(layout.left, panelBottom); //Panel bottom left
    CP_Graphics_AddVertex(layout.left, layout.top); //Return to the first point to close the shape
    CP_Graphics_EndShape();
    CP_Settings_NoStroke();

    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(game.tab.height * 0.36f);
    CP_Font_DrawText(game.tab.label, game.tab.x, game.tab.y);
}

//Draw this player's Blackjack tab and panel
static void drawGame(blackjackGame& game, const blackjackLayout& layout, float mouseX, float mouseY)
{
    drawPanel(game, layout, mouseX, mouseY);

    //Show the cards and buttons after the panel has finished dropping down
    //Below 1 means the panel is not fully open , return here so cards and buttons wait until the dropdown finishes
    if (game.panelMovement < 1.0f) return;

    //Draw one box for the dealer and one for the player
    drawHandBox(layout, layout.dealerTitleY, layout.dealerCardsY);
    drawHandBox(layout, layout.playerTitleY, layout.playerCardsY);

    //Draw the titles above each hand
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(22.0f * layout.textScale);
    CP_Font_DrawText("DEALER CARDS", layout.center, layout.dealerTitleY);
    CP_Font_DrawText("YOUR CARDS", layout.center, layout.playerTitleY);

    //Leave a space in the hand that is receiving the moving card
    //Only the first card in the queue is animated at a time
    bool dealerDrawing = game.drawCount > 0 && game.drawQueue[0].dealerCard && !game.drawQueue[0].revealCard;
    bool playerDrawing = game.drawCount > 0 && !game.drawQueue[0].dealerCard;
    bool dealerFlipping = game.drawCount > 0 && game.drawQueue[0].revealCard;
    bool hideDealerCard = game.active && !game.dealerRevealed;
    drawHand(game.dealerCards, game.dealerVisibleCount, layout, layout.dealerCardsY,
        hideDealerCard, dealerDrawing, dealerFlipping);

    //Draw one card back for the deck in the middle of the panel
    //The deck image cannot be clicked
    drawCardBack(layout.center, layout.deckY, layout.deckWidth, layout.deckWidth * 1.4f);

    drawHand(game.playerCards, game.playerVisibleCount, layout, layout.playerCardsY,
        false, playerDrawing, false);
    drawDrawing(game, layout); //Draw the moving card above the hands and deck

    //Draw the scores by the hand titles and coins between the hands
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_TextSize(24.0f * layout.textScale);
    //text holds 31 visible characters and one ending '\0'
    char text[32];
    //sprintf_s stores the score message in text , %d is replaced by the number
    //While the first dealer card is hidden , only count the revealed cards

  

    if (game.active) {

        //Only count cards that have finished moving into the hand
        sprintf_s(text, 32, ": %d ", calculateTotal(game.playerCards, game.playerVisibleCount));
        //0.047 is a chosen gap from the title centre , 1920 x 0.047 = 90.24 pixels to the right
        CP_Font_DrawText(text, layout.center + CP_System_GetWindowWidth() * 0.047f, layout.playerTitleY); //Draw the score message

        int dealerScore = game.dealerRevealed ? calculateTotal(game.dealerCards, game.dealerVisibleCount)
            : calculateShownDealerTotal(game);
        sprintf_s(text, 32, ": %d", dealerScore);
        //Use the same rightward gap for the dealer score so both rows line up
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
            //Show both final scores , including the dealer's hidden card
            //Use the stored full totals here , the visible-only dealer score was for hiding the first card during the round
            CP_Settings_TextSize(22.0f * layout.textScale);
            sprintf_s(text, 32, "You: %d  Dealer: %d", game.playerTotal, game.dealerTotal);
            //The first %d becomes playerTotal and the second %d becomes dealerTotal , text stores the complete message
            //Place the scores above You Win , You Lose or Draw
            //One sixth of a 190 pixel popup is about 31.7 pixels , subtracting it moves the score above the result
            CP_Font_DrawText(text, layout.center, layout.resultY - layout.popupHeight / 6.0f);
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
    //Update the stored card animation before drawing , this still runs when the panel is closed
    updateDrawing(game, layout); //Animations keep moving even if the panel is closed
    setupBlackjackButtons(game, layout, leftSide);
    bool wasActive = game.active; //Remember the round state before checking clicks

    //Check once when the left mouse button is pressed
    if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
    {
        //Clicking this tab opens or closes only this player's panel
        //! changes true to false or false to true
        if (IsMouseOverButton(mouseX, mouseY, game.tab))
            game.panelOpen = !game.panelOpen;
        //Wait for the panel and card animations before accepting another button click
        //The panel must be requested open , fully open , and have no card animations left
        else if (game.panelOpen && game.panelMovement >= 1.0f && game.drawCount == 0)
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
    //The button label and location depend on whether the round is active and whether a result exists
    if (game.active != wasActive)
        setupBlackjackButtons(game, layout, leftSide);
    //Update the dropdown after checking the tab click so it starts changing height on this frame
    panelAnim(game); //Each Blackjack panel has its own opening and closing movement
    //Draw the tab and the current height of the opening or closing panel
    drawGame(game, layout, mouseX, mouseY);
}

//Load the images and reset Blackjack when entering the chess game
void blackjackInit(bool versusMode)
{
    //Load card images 1 to 10
    //Array positions are 0 to 9 , the image filenames use 1 to 10 so the path adds 1 to i
    for (int i = 0; i < 10; i++)
    {
        if (blackjackCardImages[i] == NULL)
        {
            //path is temporary text for the filename , the 64 includes space for its ending '\0'
            char path[64];
            sprintf_s(path, 64, "Assets/Blackjack/Blackjack_Card_%d.png", i + 1);
            blackjackCardImages[i] = CP_Image_Load(path); //NULL means the image failed to load
        }
    }
    //Load the card back , try another path if running from the bin folder
    if (blackjackBackImage == NULL)
    {
        blackjackBackImage = CP_Image_Load("Assets/Cards/Card_Back.png");
        if (blackjackBackImage == NULL)
            blackjackBackImage = CP_Image_Load("../../Assets/Cards/Card_Back.png");
    }
    twoPlayerMode = versusMode;   //True for two players , false for single player
    //Clear the old games , active starts false so Start Blackjack is shown
    //{} also sets panelOpen to false and animation progress to 0 , so entering chess does not open the panel or deal cards
    blackjackPrimary = {};
    blackjackSecondary = {};
    blackjackPrimary.coins = 1;   //Each player starts with one coin
    blackjackSecondary.coins = 1;
    //These are ability hand IDs , 1 selects Black's right hand and 0 selects White's left hand in two player mode
    blackjackPrimary.cardLogicPlayerId = 1;   //Primary Blackjack rewards the primary ability hand
    blackjackSecondary.cardLogicPlayerId = 0; //Secondary Blackjack rewards the secondary ability hand
    //Use the current time to start the random number sequence
    //Seed once when entering the chess game , each new round then uses the next random values when shuffling
    srand((unsigned int)time(NULL));
}

//Update Blackjack every frame
void blackjackUpdate(float boardCenterX, float squareSize)
{
    //Primary belongs to the right ability hand , this is Black in two player mode
    //Keep its panel on the right so rewards and turn coins belong to the same player
    //false is the leftSide argument , false places this panel to the right of the chess board
    updateGame(blackjackPrimary, false, boardCenterX, squareSize);
    //Secondary belongs to White's left ability hand , show it only in two player mode
    //true places this panel on the left , the same update code runs using this separate game's stored values
    if (twoPlayerMode)
        updateGame(blackjackSecondary, true, boardCenterX, squareSize);
}

//Free the images and clear Blackjack when leaving the chess game
void blackjackExit(void)
{
    //The two Blackjack games share these artwork images , free each image once when leaving chess
    for (int i = 0; i < 10; i++)
    {
        if (blackjackCardImages[i] != NULL)
        {
            CP_Image_Free(blackjackCardImages[i]); //Free the loaded card image
            blackjackCardImages[i] = NULL;         //Clear the image slot
            //NULL marks this slot as empty so blackjackInit knows to load it again next time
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
    //turn uses the chess turn numbers , 0 is TURN_PLAYER and 1 is TURN_OPPONENT
    //These turn numbers are different from the ability hand IDs used when giving a win reward
    //Turn 0 adds a coin to the primary player
    if (turn == 0)
        blackjackPrimary.coins++;
    //Turn 1 adds a coin to the second player only in two player mode
    //The AI turn in single player does not give a coin
    else if (turn == 1 && twoPlayerMode)
        blackjackSecondary.coins++;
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
