#include "cprocessing.h"
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

int hand_hover(float hand_x, float hand_y, float hand_w, float hand_h, float mouse_x, float mouse_y)
{
	if ((mouse_x >= hand_x - hand_w / 2.0f) && (mouse_x <= hand_x + hand_w / 2.0f) && (mouse_y >= hand_y - hand_h / 2.0f)) {
		return 1;
	}
	return 0;
}
int card_selection(float card_x, float card_y, float card_w, float card_h, float mouse_x, float mouse_y)
{
	if ((mouse_x >= card_x - card_w / 2.0f) && (mouse_x <= card_x + card_w / 2.0f) && (mouse_y >= card_y - card_h / 2.0f) && (mouse_y <= card_y + card_h / 2.0f)) {
		return 1;
	}
	return 0;
}