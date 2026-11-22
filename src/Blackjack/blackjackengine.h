#pragma once

//Other .cpp files use these declarations to call the Blackjack functions
//Their function bodies are in blackjackengine.cpp

//Set up Blackjack , false for single player and true for two players
void blackjackInit(bool useTwoPlayers);
//Update Blackjack using the board middle X and square size
void blackjackUpdate(float boardCenterX, float squareSize);
//Free Blackjack images and clear both games when leaving
void blackjackExit(void);
//Give a coin to the player whose turn ended , 0 for primary and 1 for secondary
void blackjackAddCoin(int chessTurn);

void blackjackBotPlay(void);
bool blackjackBotTurnComplete(void);
bool blackjackRoundActive(void);
bool blackjackRoundFinished(void);
