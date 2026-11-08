#pragma once

//Names for the Blackjack results
enum BLACKJACK_RESULT
{
    BLACKJACK_ACTIVE,      //No result yet
    BLACKJACK_PLAYER_WIN,  //Player wins
    BLACKJACK_DEALER_WIN,  //Dealer wins
    BLACKJACK_DRAW         //Both totals are the same
};

//Reset Blackjack , false for single player and true for two players
void blackjackInit(bool versusMode);
//Check clicks and draw Blackjack every frame
//Use the board centre and square size to place the panel beside the board
void blackjackUpdate(float boardCenterX, float squareSize);
//Free images and clear Blackjack when leaving the chess game
void blackjackExit(void);

void blackjackBotPlay(void);

//Turn 0 gives primary a coin , turn 1 gives secondary a coin in two player mode
void blackjackAddCoin(int turn);
