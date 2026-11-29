//---------------------------------------------------------
// file:	animation.cpp
// author:	Alif/Tze Han
// email:	alifasyraaf.b@digipen.edu/tzehan.lim@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in creating the different animations.
//           Usage include animating the drawing of cards
//           from deck to hand.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#include <stdio.h>
#include <cprocessing.h>
#include <math.h>
#include <stdbool.h>
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../SFX/sfx.h"
#include "animation.h"
#include "../Utils/utils.h"


static drawAnimation abilityAnimation = {};

static float discard_timer = 0.0f; // timer that controls the rocking of the card
static float discard_scale = 1.0f; // card size multiplier, 1.0 is normal size, shrinking is adjustable
bool complete = true; // check whether the card drawing animation is completed, true = complete, false = not complete
static float swap_hover = 0.0f;
static float swap_bob_timer = 0.0f;

// ease in and out scalar movement
float easeInOut(float time)
{
    return time * time * (3.0f - 2.0f * time);
}

// from time(0,1)
float easeOutCubic(float time)
{
    float easeOut = 1.0f - time;
    return 1.0f - easeOut * easeOut * easeOut;
}


//Used by Blackjack and Card Logic
//Set the first animation stage for the current card
//Return the changed animation so the caller can save it
static drawAnimation beginDraw(drawAnimation animation)
{
    static int counter = BJSFX_PLACE1;
    //Reset animation progress , keep the cards in the queue
    animation.movement = 0.0f;
    animation.flipWidth = 1.0f;
    animation.zoom = 1.0f;
    if (animation.count == 0)
    {
        return animation;
    }

    drawRequest request = animation.queue[0];
    //Belongs to Card Logic
    if (request.abilityCard == true)
    {
        animation.stage = 0;
    }
    //Blackjack only , dealer card will go directly to stage 3 so we do not flip 
    else if (request.hiddenCard == true)
    {
        animation.stage = 3;
    }
    //Blackjack only , every other card will start from stage 1 ( flip the card)
    else
    {
        if (counter > BJSFX_PLACE4) counter = BJSFX_PLACE1;
        Play_SFX((SFX_TYPE)counter);
        counter++;

        animation.stage = 1;
    }
    return animation;
}

//Used by Card Logic 
drawAnimation Reset_Draw(drawAnimation animation)
{
    animation = {};
    return animation;
}

//Used by Card Logic 
int Cards_In_Queue(drawAnimation animation)
{
    return animation.count;
}

//Add one card animation to the queue
drawAnimation Start_Draw(drawAnimation animation, drawRequest request)
{
    if (animation.count >= 20)
    {
        return animation; //Queue is full so return
    }
    animation.queue[animation.count] = request;
    animation.count++;
    if (animation.count == 1)
    {
        drawAnimation updatedAnimation = beginDraw(animation); //Set the starting stage for this card
        animation = updatedAnimation; //Save the updated animation copy
    }
    return animation;
}

//Used by Blackjack and Card Logic
//Remove the finished animation and prepare the next card
//The caller saved the card before updating so it knows which one finished
static drawAnimation finishDraw(drawAnimation animation)
{
    for (int i = 0; i < animation.count - 1; i++)
    {
        animation.queue[i] = animation.queue[i + 1];
    }
    animation.count--;
    animation.queue[animation.count] = {};
    drawAnimation updatedAnimation = beginDraw(animation); //Set the next card animation to start
    animation = updatedAnimation; //Save the updated animation copy
    return animation; //Count went down so the caller knows a card finished
}

//Blackjack only , update the card flip and movement here
static drawAnimation updateBlackjackDraw(drawAnimation animation)
{
    float frameSeconds = CP_System_GetDt(); //Time since last frame

    //Stage 3 , move up to dealer or down to player
    if (animation.stage == 3)
    {
        animation.movement += 3.0f * frameSeconds; //2 x frameSeconds makes movement take about half a second
        if (animation.movement >= 1.0f)
        {
            return finishDraw(animation); //Card arrived , start the next animation
        }
        return animation; //Moving cards do not need the flip calculations below
    }

    float startCardWidth = animation.queue[0].fromWidth;
    if (startCardWidth < 1.0f)
    {
        startCardWidth = 1.0f; //Use at least 1 so we do not divide by 0
    }
    //500 x frameSeconds gives how many pixels to flip this frame
    //Divide by card width to get how much of its width to flip
    float flipAmount = 1000.0f * frameSeconds / startCardWidth;

    if (animation.stage == 1)
    {
        //Stage 1 , make the card back thinner
        animation.flipWidth -= flipAmount;
        if (animation.flipWidth <= 0.0f)
        {
            animation.flipWidth = 0.0f;
            animation.stage = 2; //Show the front next
        }
    }
    else if (animation.stage == 2)
    {
        //Stage 2 , make the card front wider
        animation.flipWidth += flipAmount;
        if (animation.flipWidth >= 1.0f)
        {
            animation.flipWidth = 1.0f;
            if (animation.queue[0].revealCard == true)
            {
                return finishDraw(animation); //Dealer reveal stays in the same slot
            }
            animation.stage = 3; //Move a new card to its hand next
        }
    }
    return animation; //Return this frame's animation progress
}

//Check if the animation is for Blackjack or Card Logic
drawAnimation Update_Draw(drawAnimation animation)
{
    static float timer = 0;

    if (timer > 0)
    {
        timer -= CP_System_GetDt();
    }

    if (animation.count == 0)
    {
        return animation;
    }
    drawRequest request = animation.queue[0]; //Get a copy of the card currently animating
    //Blackjack cards use the 3 stages above
    if (request.abilityCard == false)
    {
        return updateBlackjackDraw(animation); //If card is blacjack call updateBlackjackDraw instead 
    }

    //Belongs to Card Logic only from here to the end of this function
    float dt = CP_System_GetDt();
    float movespeed = 3.0f * dt; //Travel from 0 to 1 in about half a second
    float width = request.fromWidth;
    if (width < 1.0f)
    {
        width = 1.0f;
    }
    float flipspeed = 1500.0f * dt / width; //Convert pixels to a width multiplier from 0 to 1

    //Stage 0 is the ability card travelling from the bottom to its middle position
    if (animation.stage == 0)
    {
        animation.movement += movespeed;
        if (animation.movement >= 1.0f)
        {
            animation.movement = 0.0f;
            animation.stage = 1; //Reached the middle , shrink the back next
        }
    }
    else if (animation.stage == 1)
    { //Shrink the back from full width to a thin edge
        animation.flipWidth -= flipspeed;
        if (animation.flipWidth <= 0.0f)
        {
            animation.flipWidth = 0.0f;
            animation.stage = 2; //Switch pictures at the thin edge
            timer = 5.0f;
        }
    }
    else if (animation.stage == 2)
    { //Show the front and expand it back to full width
        if (animation.flipWidth < 1.0f)
        {
            animation.flipWidth += flipspeed;
            if (animation.flipWidth > 1.0f)
            {
                animation.flipWidth = 1.0f;
            }
        }
        else if (request.abilityCard == true)
        {
            if (request.automatic == true)
            {
                animation.stage = 3;
                return animation;
            }

            //Player ability cards keep their hover effect and wait for a click on the revealed card
            float targetZoom = 1.0f;
            bool hovered = card_selection(request.flipX, request.flipY, request.fromWidth * animation.zoom,
                request.fromWidth * request.heightRatio * animation.zoom,
                CP_Input_GetMouseX(), CP_Input_GetMouseY());
            if (hovered == true)
            {
                targetZoom = 2.0f;
            }
            animation.zoom += (targetZoom - animation.zoom) * 10.0f * dt;
            if (animation.zoom < 1.0f)
            {
                animation.zoom = 1.0f;
            }
            if (animation.zoom > 2.0f)
            {
                animation.zoom = 2.0f;
            }
            if ((CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) != 0 &&
                card_selection(request.flipX, request.flipY, request.fromWidth * animation.zoom,
                    request.fromWidth * request.heightRatio * animation.zoom, CP_Input_GetMouseX(),
                    CP_Input_GetMouseY()) != 0) || timer < 0.0f)
            {
                animation.stage = 3;
            }
        }
    }
    else if (animation.stage == 3)
    { //Move the card from its flip position to its hand
        animation.movement += movespeed;
        if (request.abilityCard == true)
        {
            animation.zoom += (1.0f - animation.zoom) * 10.0f * dt;
            if (animation.zoom < 1.0f)
            {
                animation.zoom = 1.0f; //A slow frame must not shrink below normal size
            }
        }
        if (animation.movement >= 1.0f)
        {
            return finishDraw(animation);
        }
    }
    return animation; //The ability wrapper saves the updated progress
}

//Draw the card currently animating
//void Draw_Anim_2(drawAnimation animation)
void Draw_Anim_2(drawAnimation animation, int opacity)
{
    if (animation.count == 0)
    {
        return;
    }
    drawRequest request = animation.queue[0];
    //Start at the flip position , then get position and size for the current stage
    float x = request.flipX;
    float y = request.flipY;
    float width = request.fromWidth * animation.flipWidth;  //Only width shrinks during a flip
    float height = request.fromWidth * request.heightRatio; //Keep height the same so the card looks like it is flipping

    //Belongs to Card Logic only 
    if (animation.stage == 0)
    {
        x = CP_Math_LerpFloat(request.fromX, request.flipX, animation.movement);
        y = CP_Math_LerpFloat(request.fromY, request.flipY, animation.movement);
        width = request.fromWidth;
    }
    //Only ability cards change zoom 
    else if (animation.stage == 2)
    {
        width *= animation.zoom;
        height *= animation.zoom;
    }
    //Move the card to its hand
    else if (animation.stage == 3)
    {
        //Lerp = start + (end - start) x progress , 0 is start and 1 is end
        //Dealer Y is smaller so it moves up , player Y is larger so it moves down
        x = CP_Math_LerpFloat(request.flipX, request.toX, animation.movement);
        y = CP_Math_LerpFloat(request.flipY, request.toY, animation.movement);
        width = CP_Math_LerpFloat(request.fromWidth, request.toWidth, animation.movement) * animation.zoom;
        height = width * request.heightRatio;
    }

    //Get the card front image first
    CP_Image image = request.frontImage;
    //Show the card back before it flips to the front
    //Keep the hidden dealer card face down during movement
    if (animation.stage <= 1 || request.hiddenCard == true)
    {
        image = request.backImage;
    }
    if (image == NULL || width <= 0.0f)
    {
        return; //Skip drawing if the image is missing or width is 0
    }
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(image, x, y, width, height, opacity);
}

//Blackjack only , move the tab open or closed
float Update_Dropdown(float panelProgress, bool panelOpen)
{
    //Return the changed progress so the tab can save it
    float progressStep = 5.0f * CP_System_GetDt();
    if (panelOpen == true)
    {
        panelProgress += progressStep;
    }
    else
    {
        panelProgress -= progressStep;
    }
    if (panelProgress > 1.0f)
    {
        panelProgress = 1.0f;
    }
    else if (panelProgress < 0.0f)
    {
        panelProgress = 0.0f;
    }
    return panelProgress;
}


bool Start_Draw(int handsize, float target_x, float target_y, Card drawn, bool automatic, int owner)
{
    if (handsize >= max_handsize)
    {
        return false;
    }

    drawRequest request = {};
    request.card = drawn;
    request.frontImage = drawn.image;
    request.backImage = back;
    request.abilityCard = true;
    request.automatic = automatic;
    request.fromX = CP_System_GetWindowWidth() / 2.0f;
    request.fromY = (float)CP_System_GetWindowHeight();
    request.flipX = request.fromX;
    request.flipY = CP_System_GetWindowHeight() * 0.4f;
    request.toX = target_x;
    request.toY = target_y;
    request.fromWidth = cardwidth;
    request.toWidth = cardwidth;
    request.heightRatio = cardheight / cardwidth;
    request.owner = owner;
    int cardsBefore = abilityAnimation.count;
    abilityAnimation = Start_Draw(abilityAnimation, request);
    return abilityAnimation.count > cardsBefore;
}


int Cards_In_Queue()
{
    return Cards_In_Queue(abilityAnimation);
}


int Cards_In_Queue(int owner)
{
    int mine = 0;
    for (int i = 0; i < abilityAnimation.count; i++) {
        if (abilityAnimation.queue[i].owner == owner) {
            mine++;
        }
    }
    return mine;
}


bool Card_Arriving(int owner)
{
    return abilityAnimation.count > 0 && abilityAnimation.stage == 3 && abilityAnimation.queue[0].owner == owner;
}


void Reset_Draw()
{
    abilityAnimation = Reset_Draw(abilityAnimation);
}


bool Update_Draw(Card* landed, int owner)
{
    if (abilityAnimation.count == 0 || abilityAnimation.queue[0].owner != owner)
    {
        return false;
    }
    Card card = abilityAnimation.queue[0].card;
    int cardsBefore = abilityAnimation.count;
    abilityAnimation = Update_Draw(abilityAnimation);
    complete = abilityAnimation.count < cardsBefore;
    if (complete == true)
    {
        *landed = card;
    }
    return complete;
}


void Draw_Anim()
{
    if (abilityAnimation.count > 0 && abilityAnimation.queue[0].automatic == true) { // checks whether there is a card in draw queue and if the card being drawn is the bots or players
        return;                                                                      // bots card are set to automatic == true, so no drawing animation plays
    }

    Draw_Anim_2(abilityAnimation);
}


// if check inZone is true, given by cardlogic.cpp
void Discard_Anim_Update(bool inZone) // if inZone is true means user mouse holding card is within discard zone
{
    float dt = CP_System_GetDt();
    float target = inZone ? 0.6f : 1.0f; // size transformation, left desired size : right original size outside zone
    float timing = CP_Math_ClampFloat(12.0f * dt, 0.0f, 1.0f); // scaling timing
    discard_scale = CP_Math_LerpFloat(discard_scale, target, timing); // scaling of based on original size and target size

    if (inZone) discard_timer += dt; // card rotation timer that runs when within discard zone
}


void Discard_Anim(float cardX, float cardY, Card heldcard)
{
    float strength = (1.0f - discard_scale) / 0.4f; // strength of card rotation based on scale

    float angle = sinf(discard_timer * 4.0f) * 10.0f * strength; // card rotation from left to right

    // drawing of card within discard zone
    CP_Image_DrawAdvanced(heldcard.image, cardX, cardY, cardwidth * discard_scale, cardheight * discard_scale, 255, angle);
}

void Discard_Anim_Reset(void) // reset values
{
    discard_timer = 0.0f;
    discard_scale = 1.0f;
}

void Draw_Swap_Icon(float size, bool overPiece)
{
    float dt = CP_System_GetDt();

    if (!isSWAPActive || isSwapping)
    {
        swap_hover = 0.0f; // reset values
        swap_bob_timer = 0.0f;
        return; // draw nothing if swap ability or swapping is not active
    }

    float target = overPiece ? 1.0f : 0.0f; // check whether hovering over a piece
    swap_hover = CP_Math_LerpFloat(swap_hover, target, CP_Math_ClampFloat(10.0f * dt, 0.0f, 1.0f)); // smooth movement
    if (overPiece) {
        swap_bob_timer += dt; // timer to run while over a piece
    }

    float push = 0.5f * (1.0f - cosf(swap_bob_timer * 5.0f)); // give the animation a smooth motion, swap * speed
    float move = push * size * 0.18f * swap_hover; // how far up it goes, push * (how far it travels) * fade the motion in and out

    float mx = CP_Input_GetMouseX();
    float my = CP_Input_GetMouseY();

    float h = size; // arrow height and width
    float w = size * CP_Image_GetWidth(swapIcon) / CP_Image_GetHeight(swapIcon);
    float spacing = w * 0.6f; // dist from mouse to either arrows center

    CP_Image_DrawAdvanced(swapIcon, mx - spacing, my - move, w, h, 255, 0.0f); // draw both arrows
    CP_Image_DrawAdvanced(swapIcon, mx + spacing, my + move, w, h, 255, 180.0f);
}
