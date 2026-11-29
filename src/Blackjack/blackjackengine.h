//---------------------------------------------------------
// file:     blackjackengine.h
// author:   Alif
// email:    alifasyraaf.b@digipen.edu	       
//
// brief:    Main declaration for functions and variables
//           used in creating blackjack engine.
//           Used in both single and multiplayer
//			 Contains all things related to the game of
//			 blackjack, from the drawing of cards, playing
//			 of game, and related UI
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once

//Other .cpp files use these declarations to call the Blackjack functions
//Their function bodies are in blackjackengine.cpp

extern int roundInProgress;

//Set up Blackjack , false for single player and true for two players
void blackjackInit(bool useTwoPlayers);
//Update Blackjack using the fixed 1600 x 900 layout
void blackjackUpdate(void);
//Free Blackjack images and clear both games when leaving
void blackjackExit(void);
//Give a coin to the player whose turn ended , 0 for primary and 1 for secondary
void blackjackAddCoin(int chessTurn);

void blackjackBotPlay(int difficulty_level);
bool blackjackBotTurnComplete(void);
bool blackjackRoundActive(void);
bool blackjackRoundFinished(void);
