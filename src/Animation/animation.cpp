#include <stdio.h>
#include <cprocessing.h>
#include <math.h>
#include <stdbool.h>
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "animation.h"
#include "../Utils/utils.h"

//Belongs to Card Logic only
//Ability cards use this state , each Blackjack game supplies a separate state
static drawAnimation abilityAnimation = {};

static float discard_timer = 0.0f; // timer that controls the rocking of the card
static float discard_scale = 1.0f; // card size multiplier, 1.0 is normal size, shrinking is adjustable

//Used by Blackjack and Card Logic
//Set the first animation stage for the current card
//Return the changed animation so the caller can save it
static drawAnimation beginDraw(drawAnimation animation)
{
    //Reset animation progress , keep the cards in the queue
    animation.movement = 0.0f;
    animation.flipWidth = 1.0f;
    animation.zoom = 1.0f;
    if (animation.count == 0)
    {
        return animation;
    }

    drawRequest request = animation.queue[0];
    //Belongs to Card Logic only , ability cards start by moving to the middle
    if (request.abilityCard == true)
    {
        animation.stage = 0;
    }
    //Blackjack only , move the hidden dealer card face down
    else if (request.hiddenCard == true)
    {
        animation.stage = 3; //Hidden dealer card does not flip yet
    }
    //Blackjack only , other cards flip first
    else
    {
        animation.stage = 1; //Start Blackjack cards at the deck flip position
    }
    return animation;
}

//Used by Card Logic only in the current code , its Reset_Draw() wrapper calls this
drawAnimation Reset_Draw(drawAnimation animation)
{
    animation = {}; //Clear only this game's queue and progress
    return animation;
}

//Used by Card Logic only in the current code , its Cards_In_Queue() wrapper calls this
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
        animation = beginDraw(animation); //Set the starting stage for this card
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
    animation = beginDraw(animation); //Set the next card animation to start
    return animation; //Count went down so the caller knows a card finished
}

//Blackjack stage 1 , make the card back thinner
static drawAnimation shrinkBlackjackCard(drawAnimation animation, float flipStep)
{
    animation.flipWidth -= flipStep;
    if (animation.flipWidth <= 0.0f)
    {
        animation.flipWidth = 0.0f; //Card width is now 0
        animation.stage = 2;        //Change to the front and make it wider next
    }
    return animation;
}

//Blackjack stage 2 , make the card front wider
static drawAnimation expandBlackjackCard(drawAnimation animation, float flipStep)
{
    animation.flipWidth += flipStep;
    if (animation.flipWidth < 1.0f)
    {
        return animation; //Card is not full width yet so continue next frame
    }

    animation.flipWidth = 1.0f; //Card is back to full width
    if (animation.queue[0].revealCard == true)
    {
        //Dealer reveal only flips the card , it stays in its hand slot
        animation = finishDraw(animation);
    }
    else
    {
        animation.stage = 3; //Move the new card to its hand next
    }
    return animation;
}

//Blackjack stage 3 , move up to dealer or down to player
static drawAnimation moveBlackjackCard(drawAnimation animation, float moveStep)
{
    animation.movement += moveStep;
    if (animation.movement >= 1.0f)
    {
        animation = finishDraw(animation); //Card arrived so start the next animation
    }
    return animation;
}

//Update the current Blackjack card animation stage
static drawAnimation updateBlackjackDraw(drawAnimation animation)
{
    float dt = CP_System_GetDt(); //Time since last frame
    float cardWidth = animation.queue[0].fromWidth;
    if (cardWidth < 1.0f)
    {
        cardWidth = 1.0f; //Use at least 1 so we do not divide by 0
    }
    //500 x dt gives how many pixels to flip this frame
    float flipPixels = 500.0f * dt;
    //Divide by card width to get how much of its width to flip
    float flipStep = flipPixels / cardWidth;
    float moveStep = 2.0f * dt; //2 x dt makes movement take about half a second

    if (animation.stage == 1)
    {
        animation = shrinkBlackjackCard(animation, flipStep);
    }
    else if (animation.stage == 2)
    {
        animation = expandBlackjackCard(animation, flipStep);
    }
    else if (animation.stage == 3)
    {
        animation = moveBlackjackCard(animation, moveStep);
    }
    return animation; //Return this frame's animation progress
}

//Check if the animation is for Blackjack or Card Logic
drawAnimation Update_Draw(drawAnimation animation)
{
    if (animation.count == 0)
    {
        return animation;
    }
    drawRequest request = animation.queue[0]; //Get a copy of the card currently animating
    //Blackjack cards use the 3 stages above
    if (request.abilityCard == false)
    {
        return updateBlackjackDraw(animation); //Update Blackjack animation here
    }

    //Belongs to Card Logic only from here to the end of this function
    //Blackjack returned above , so these stages handle ability cards
    float dt = CP_System_GetDt();
    float movespeed = 2.0f * dt; //Travel from 0 to 1 in about half a second
    float width = request.fromWidth;
    if (width < 1.0f)
    {
        width = 1.0f;
    }
    float flipspeed = 500.0f * dt / width; //Convert pixels to a width multiplier from 0 to 1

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
            //Ability cards keep their hover effect and wait for a click on the revealed card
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
            if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) != 0 &&
                card_selection(request.flipX, request.flipY, request.fromWidth * animation.zoom,
                               request.fromWidth * request.heightRatio * animation.zoom, CP_Input_GetMouseX(),
                               CP_Input_GetMouseY()) != 0)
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
void Draw_Anim(drawAnimation animation)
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

    //Belongs to Card Logic only , Blackjack does not use stage 0
    if (animation.stage == 0)
    {
        x = CP_Math_LerpFloat(request.fromX, request.flipX, animation.movement);
        y = CP_Math_LerpFloat(request.fromY, request.flipY, animation.movement);
        width = request.fromWidth;
    }
    //Only ability cards change zoom , Blackjack stays at 1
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
    bool faceDown = false;
    if (animation.stage <= 1)
    {
        faceDown = true; //Show the card back before it flips to the front
    }
    //Keep the hidden dealer card face down during movement
    if (request.hiddenCard == true)
    {
        faceDown = true;
    }
    CP_Image image = request.frontImage;
    if (faceDown == true)
    {
        image = request.backImage;
    }
    if (image == NULL || width <= 0.0f)
    {
        return; //Skip drawing if the image is missing or width is 0
    }
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(image, x, y, width, height, 255);
}

//Blackjack only , move the tab open or closed
float Update_Dropdown(float progress, bool open)
{
    //Return the changed progress so the tab can save it
    float speed = 2.0f * CP_System_GetDt();
    if (open == true)
    {
        progress += speed;
    }
    else
    {
        progress -= speed;
    }
    if (progress > 1.0f)
    {
        progress = 1.0f;
    }
    if (progress < 0.0f)
    {
        progress = 0.0f;
    }
    return progress;
}

//Belongs to Card Logic only
//Build an ability request , its animation uses the middle travel and waits for a click
//Return true only when the shared queue accepted it
bool Start_Draw(int handsize, float target_x, float target_y, Card drawn)
{
    if (handsize >= max_handsize)
    {
        return false;
    }
    //Create a variable using the drawRequest struct defined in animation.h
    drawRequest request = {};
    request.card = drawn;
    request.frontImage = drawn.image;
    request.backImage = back;
    request.abilityCard = true; //Blackjack leaves this false for automatic deck-to-hand animation
    request.fromX = CP_System_GetWindowWidth() / 2.0f;
    request.fromY = (float)CP_System_GetWindowHeight();
    request.flipX = request.fromX;
    request.flipY = CP_System_GetWindowHeight() * 0.4f;
    request.toX = target_x;
    request.toY = target_y;
    request.fromWidth = cardwidth;
    request.toWidth = cardwidth;
    request.heightRatio = cardheight / cardwidth;
    int cardsBefore = abilityAnimation.count; //Remember the count before trying to add this card
    abilityAnimation = Start_Draw(abilityAnimation, request); //Save the returned queue
    return abilityAnimation.count > cardsBefore; //True means the new request was accepted
}

//Belongs to Card Logic only , count its active and waiting ability cards
int Cards_In_Queue()
{
    return Cards_In_Queue(abilityAnimation);
}
//Belongs to Card Logic only , check if an ability card is moving into the hand
bool Card_Arriving()
{
    return abilityAnimation.count > 0 && abilityAnimation.stage == 3;
}

//Belongs to Card Logic only , clear its ability card animation
void Reset_Draw()
{
    abilityAnimation = Reset_Draw(abilityAnimation); //Save the cleared copy
}

//Belongs to Card Logic only , return the ability card when its animation finishes
bool Update_Draw(Card* landed)
{
    if (abilityAnimation.count == 0)
    {
        return false;
    }
    Card card = abilityAnimation.queue[0].card; //Save this card before the update can remove its request
    int cardsBefore = abilityAnimation.count;
    abilityAnimation = Update_Draw(abilityAnimation); //Save this frame's progress
    bool complete = abilityAnimation.count < cardsBefore; //One fewer request means the first card finished
    if (complete == true)
    {
        *landed = card; //Keep Card Logic's original output pointer interface
    }
    return complete;
}

//Belongs to Card Logic only , draw its ability card using the shared drawing function
void Draw_Anim()
{
    Draw_Anim(abilityAnimation);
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
