#include "cprocessing.h"
#include <stdio.h>
#include <math.h>

float hand_hover_movement(float handwidth, float handheight, float windowwidth, float windowheight, float mousehoverx, float mousehovery)
{
	if ((mousehoverx >= (windowwidth / 2) - (handwidth / 2)) && (mousehoverx <= (windowwidth / 2) + (handwidth / 2))) {
		if (mousehovery >= (windowheight - handheight)) {
			return 1;
		}
	}
	return 0;
}
