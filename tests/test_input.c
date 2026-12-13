#include <stdio.h>
#include "../src/input.h"
static int fails;
#define EXPECT(cond, msg) do { if (!(cond)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)
static void set(InputDevice d) { input_update(&d); }
int main(void) {
    InputDevice d;
    input_default_config(&input_cfg);
    d = (InputDevice){0}; d.btn_flip = 1; set(d);
    EXPECT((input_joy() & 0x01) == 0, "flip button -> joystick up");
    d = (InputDevice){0}; d.dpad_up = 1; set(d);
    EXPECT((input_joy() & 0x01) == 0, "D-pad up -> up");
    d = (InputDevice){0}; d.dpad_down = 1; set(d);
    EXPECT((input_joy() & 0x02) == 0, "D-pad down -> down");
    d = (InputDevice){0}; d.stick_x = 5000; set(d);
    EXPECT((input_joy() & 0x08) != 0, "stick inside dead-zone ignored");
    d.stick_x = 20000; set(d);
    EXPECT((input_joy() & 0x08) == 0, "stick right -> right");
    d = (InputDevice){0}; d.stick_y = -20000; set(d);
    EXPECT((input_joy() & 0x01) == 0, "stick up -> up");
    d = (InputDevice){0}; d.dpad_left = 1; d.stick_x = 30000; set(d);
    EXPECT((input_joy() & 0x0C) == 0x0C, "left+right together cancel (impossible on a real stick)");
    d = (InputDevice){0}; d.btn_drop = 1; set(d);
    EXPECT((input_joy() & 0x10) == 0, "drop -> fire");
    d = (InputDevice){0}; d.btn_confirm = 1; set(d);
    EXPECT((input_joy() & 0x10) == 0 && input_confirm_held(), "confirm -> fire");
    d = (InputDevice){0}; d.btn_start = 1; set(d);
    EXPECT(input_pause_pressed(), "pause button pressed");
    set(d);
    EXPECT(!input_pause_pressed(), "held pause button is one press");
    d = (InputDevice){0}; set(d);
    EXPECT(input_joy() == 0xFF, "nothing held -> $FF");
    printf("%d failures\n", fails); return fails != 0;
}
