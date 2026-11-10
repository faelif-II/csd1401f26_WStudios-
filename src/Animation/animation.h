#pragma once
void Start_Draw(int* handsize, float target_x, float target_y, Card drawn);
int Card_Arriving();
int Drawing_Anim(float fromX, float fromY, float toX, float toY, Card drawncard, Card* landed);
void Reset_Draw();
int Cards_In_Queue();
int Update_Draw(Card* landed);
void Draw_Anim();

void Discard_Anim_Update(bool inZone);
void Discard_Anim(float cardX, float cardY, Card heldcard);
void Discard_Anim_Reset(void);
