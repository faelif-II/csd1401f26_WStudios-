#pragma once

//Other .cpp files use these declarations to call the Blackjack functions
//Their function bodies are in blackjackengine.cpp

extern int roundInProgress;

//Set up Blackjack , false for single player and true for two players
void blackjackInit(bool useTwoPlayers);
//Update Blackjack using the fixed 1920 x 1080 layout
void blackjackUpdate(void);
//Free Blackjack images and clear both games when leaving
void blackjackExit(void);
//Give a coin to the player whose turn ended , 0 for primary and 1 for secondary
void blackjackAddCoin(int chessTurn);

void blackjackBotPlay(int difficulty_level);
bool blackjackBotTurnComplete(void);
bool blackjackRoundActive(void);
bool blackjackRoundFinished(void);
