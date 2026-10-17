#include "cprocessing.h"
#include "utils.h"

int settings_is_mouse_over(float mouse_x, float mouse_y, button button)
{
    float half_w = button.width / 2.0f;
    float half_h = button.height / 2.0f;
    return (mouse_x >= button.x - half_w && mouse_x <= button.x + half_w && mouse_y >= button.y - half_h && mouse_y <= button.y + half_h);
}

int IsMouseOverButton(float mouseX, float mouseY, button btn)
{
    float halfW = btn.width / 2.0f;
    float halfH = btn.height / 2.0f;
    return (mouseX >= btn.x - halfW && mouseX <= btn.x + halfW && mouseY >= btn.y - halfH && mouseY <= btn.y + halfH);
}