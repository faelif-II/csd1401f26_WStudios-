#pragma once

void VFX_Init();
void VFX_Exit();
void Draw_Glow(float posX, float posY, float width, float height, float pulseRate, CP_Color color);
void Generate_Bubbles(float posX, float posY, float particleSize, float width, float height, float generateAmount, float flySpeed, float deathTime, CP_Color color);