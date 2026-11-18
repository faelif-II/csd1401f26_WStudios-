#pragma once

void VFX_Init();
void VFX_Exit();
void Draw_Glow(float posX, float posY, float width, float height, float pulseRate, CP_Color color);
void Generate_Bubbles(float posX, float posY, float particleSize, float width, float height, float generateAmount, float flySpeed, float deathTime, CP_Color color);
void Generate_Explosion(float posX, float posY, float speed, float deathTime, int* toGenerateAmount, CP_Color color);
void PostEffect_ScreenShake(float duration, float strength, int* isShaking);
void Generate_Triangles(float posX, float posY, float particleSize, float width, float generateAmount, float flySpeed, float deathTime, CP_Color color, bool emit);