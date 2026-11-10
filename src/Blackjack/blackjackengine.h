#pragma once

//Set up Blackjack , false for single player and true for two players
void blackjackInit(bool versusMode);
//Update Blackjack using the board middle X and square size
void blackjackUpdate(float boardCenterX, float squareSize);
//Free Blackjack images and clear both games when leaving
void blackjackExit(void);
//Give primary a coin for turn 0 , secondary for turn 1 in two player mode
void blackjackAddCoin(int turn);

void blackjackBotPlay(void);

