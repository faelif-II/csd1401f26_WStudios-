#pragma once
void Start_Draw(int* handsize, float target_x, float target_y, Card drawn);
int Drawing_Anim(float fromX, float fromY, float toX, float toY, Card drawncard);
void Update_Draw();
//Stop and clear the current ability card animation
//This resets the queue , stage , position , size and finished signal , it does not choose or award a card
void Reset_Draw();
