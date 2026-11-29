//---------------------------------------------------------
// file:     utils.h
// author:   Richard/Haizal/Tze Han/Alif
// email:    marzanrichardpaul.p@digipen.edu/haizal.chew@digipen.edu
//           /tzehan.lim@digipen.edu/alifasyraaf.b@digipen.edu
//
// brief:    Contains the declaration of universal functions
//			 that can be used repeatedly throughout the other files.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once
#include "cprocessing.h"
#define BG_UTILS_HLTH_WIDTH (450.0f * 0.9f)
#define BG_UTILS_HLTH_HEIGHT (189.0f * 0.9f)
#define BG_PADDING 80.0f

typedef struct button
{
    const char* label;
    float x, y;
    float width, height;
    CP_Color baseColor;
    CP_Color hoverColor;
} button;

int settings_is_mouse_over(float mouse_x, float mouse_y, button button);
int IsMouseOverButton(float mouseX, float mouseY, button btn);
int DrawButton(float mouseX, float mouseY, button btn);

void initUtilsBackground(int isSecondPlayerExist);
void UnloadUtilsBackground(int isSecondPlayerExist);
void DrawHeart(float size, float posX, float posY);
void DrawHealth(int health, float posX, float posY, int isSecondPlayer);
//void ResetHealth();
void basicFrameRateCounter();


int hand_hover(float hand_x, float hand_y, float hand_w, float hand_h, float mouse_x, float mouse_y);
int card_selection(float card_x, float card_y, float card_w, float card_h, float mouse_x, float mouse_y);
void CP_Image_Draw_ScaledBy9Slice(CP_Image img, float posX, float posY, float width, float height, int opacity);
void DrawTimer(float posX, float posY, float textSize, int timeInSeconds);