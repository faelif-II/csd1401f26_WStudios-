#pragma once
#include "cprocessing.h"

int IsAreaClicked(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y);
int IsCircleClicked(float circle_center_x, float circle_center_y, float diameter, float click_x, float click_y);
int IsAreaHover(int area_center_x, int area_center_y, int area_width, int area_height);
int AreCirclesIntersecting(float c1_x, float c1_y, float r1, float c2_x, float c2_y, float r2);
int CreateButton(int positionX, int positionY, CP_Color buttonColor, CP_Color textColor, float textSize, float padding, char text[]);