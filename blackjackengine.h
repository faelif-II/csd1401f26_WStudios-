#pragma once

//Names for the Blackjack results
//This enum stores one outcome at a time , it is separate from the bool that says whether a round is running
enum BLACKJACK_RESULT
{
    BLACKJACK_ACTIVE,      //No result yet
    BLACKJACK_PLAYER_WIN,  //Player wins
    BLACKJACK_DEALER_WIN,  //Dealer wins
    BLACKJACK_DRAW         //Both totals are the same
};

//Reset Blackjack , false for single player and true for two players
//Call once when entering chess , it loads the pictures and starts each player with one coin and a closed panel
void blackjackInit(bool versusMode);
//Check clicks and draw Blackjack every frame
//Use the board centre and square size to place the panel beside the board
//Call every frame so button clicks , card movement and the dropdown keep updating
void blackjackUpdate(float boardCenterX, float squareSize);
//Free images and clear Blackjack when leaving the chess game
//Call once on exit so the next chess game starts without cards or animations from this game
void blackjackExit(void);

void blackjackBotPlay(void);

//Turn 0 gives primary a coin , turn 1 gives secondary a coin in two player mode
//Call after the chess turn changes , single player opponent turns do not give the human another coin
void blackjackAddCoin(int turn);
