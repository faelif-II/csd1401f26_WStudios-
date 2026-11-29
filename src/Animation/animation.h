//---------------------------------------------------------
// file:     animation.h
// author:   Alif/Tze Han
// email:    tzehan.lim@digipen.edu
//           alifasyraaf.b@digipen.edu	
//
// brief:    Main declaration for functions and variables
//           used in creating the different animations.
//           Usage include animating the drawing of cards
//           from deck to hand.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once
#include "cprocessing.h"
#include "../CardLogic/cardlogic.h"

//Store the image and positions for one card animation
struct drawRequest
{
    Card card;           //The ability Card returned when its animation lands
    CP_Image frontImage; //Card front image
    CP_Image backImage;  //Card back image
    bool dealerCard;     //True for dealer card , false for player card
    int cardIndex;       //Hand array index , 0 is the first card
    int blackjackHandIndex; //Blackjack only , 0 is first hand and 1 is split hand
    bool revealCard;     //True flips dealer first card at its current position
    bool hiddenCard;     //True keeps the card face down while moving
    bool abilityCard;    //True for ability animation , false for Blackjack animation
    bool automatic;      //True when the card should move to the hand without a click
    float fromX;         //Starting centre X
    float fromY;         //Starting centre Y
    float flipX;         //X where card flips
    float flipY;         //Y where card flips
    float toX;           //X where the card will land in the hand
    float toY;           //Y where the card will land in the hand
    float fromWidth;     //Card width at start
    float toWidth;       //Card width when it reaches the hand
    float heightRatio;   //Card height = width x this value
    int owner;           //Checks the card belongs to who, 0 = primary hand, 1 = secondary hand
};

//Each Blackjack has its own animation data , ability cards have a separate copy
struct drawAnimation
{
    drawRequest queue[20]; //Up to 20 animations , slot 0 plays first
    int count;             //How many animations are playing or waiting
    int stage;             //0 move to middle , 1 shrink back , 2 expand front or wait , 3 move to hand
    float movement;        //Movement progress , 0 is start and 1 is end
    float flipWidth;       //1 means full width , 0 means card is a thin edge
    float zoom;            //Zoom for ability cards , Blackjack stays at 1
};

extern bool complete; // check for completion of card drawing animation, used in pvp

//Save the returned animation using animation = functionName(animation)
drawAnimation Start_Draw(drawAnimation animation, drawRequest request);
//Count goes down when an animation finishes
drawAnimation Update_Draw(drawAnimation animation);
void Draw_Anim_2(drawAnimation animation, int opacity = 255);
//Blackjack passes its fade opacity , ability cards use 255 by default
//void Draw_Anim(drawAnimation animation, int opacity = 255);
int Cards_In_Queue(drawAnimation animation);
drawAnimation Reset_Draw(drawAnimation animation);

//Blackjack only , move progress to 1 to open or 0 to close
//Save progress using panelProgress = Update_Dropdown(panelProgress , panelOpen)
float Update_Dropdown(float panelProgress, bool panelOpen);

//These versions use the ability state kept inside animation.cpp
bool Start_Draw(int handsize, float target_x, float target_y, Card drawn, bool automatic = false, int owner = 0);
bool Card_Arriving(int owner); //True only while the active ability card is travelling into its hand
void Reset_Draw();
int Cards_In_Queue();
bool Update_Draw(Card* landed, int owner);
void Draw_Anim();
int Cards_In_Queue(int owner); // counts the number of cards in the draw queue that belong to a particular hand

void Discard_Anim_Update(bool inZone);
void Discard_Anim(float cardX, float cardY, Card heldcard);
void Discard_Anim_Reset(void);

float easeInOut(float time);
float easeOutCubic(float time);
void Draw_Swap_Icon(float size, bool overPiece);
