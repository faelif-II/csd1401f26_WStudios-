//---------------------------------------------------------
// file:     vfx.h
// author:   Haizal
// email:    haizal.chew@digipen.edu
//
// brief:    Contains the declaration of functions used in
//			 creating the VFX and particle effects.
//			 Creates and holds the data used for the particle
//           system, which is just a large series of transform points
//           manipulated individually under the generator. Also contains
//           other miscallenous visual effect such as screen-shake.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once

extern float groundPlacePosX;
extern float groundPlacePosY;
extern int groundPlaceToGenerateAmount;
extern int toGenerateExplosionAmount;
extern int coinSprayToGenerateAmount;
extern int addPopupToGenerateAmount;
extern int isFlamesRunning;
extern int isShaking;

enum VFXGLOWCOLOR {
	WHITE,
	ORANGE,
	PURPLE,
	RED
};


void VFX_Init();
void VFX_Exit();

void Draw_Glow(float posX, float posY, float width, float height, float pulseRate, VFXGLOWCOLOR color);

void Generate_Bubbles(float posX, float posY, float particleSize, float width, float height, float generateAmount, float flySpeed, float deathTime, CP_Color color);
void Generate_Explosion(float posX, float posY, float speed, float deathTime, CP_Color color, int generateOnly);
void Generate_GroundPlace(float size, float speed, float deathTime, CP_Color color);
void Generate_FlamesFlicker(float posX, float posY, float size, float speed, float deathTime, float generateAmount, float generateRate, CP_Color color);
void Generate_AddPopup(float posX, float posY, float size, float speed, float deathTime, CP_Color color);
void Generate_CoinSpray(float posX, float posY, float size, float deathTime, CP_Color color, int toGenerateOnly);

void PostEffect_ScreenShake(float duration, float strength);
void PostEffect_Vignette(float pulseRate);
void Generate_Triangles(float posX, float posY, float particleSize, float width, float generateAmount, float flySpeed, float deathTime, CP_Color color, bool emit);
void Generate_Cross(float posX, float posY, float particleSize, float width, float generateAmount, float flySpeed, float deathTime, CP_Color color, bool emit);


extern int isDrawWarningText;
void Generate_AddWarningText(float posX, float posY, float size, float speed, float deathTime,const char* text, CP_Color color);

extern int isDrawGlobalText;
void Generate_AddGlobalText(float posX, float posY, float size, float speed, float deathTime, const char* text, CP_Color color);

//void Init_Shader_Flames();
//void Shader_Flames();
//void Exit_Shader_Flames();

// DEBUGGING
//void Create_Glow_File(CP_Color color);
