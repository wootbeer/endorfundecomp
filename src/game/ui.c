/*
 * ui.c: the status window, the dialogs and the menu commands (0x00411c60 - 0x00416e70)
 *
 * Decompiled so far: the keyboard map, the four keys that roll the cube. The rest of the object
 * (child windows, the options and keyboard dialogs, the menu command handlers) is still in
 * gen_pending.c for the port; see docs/PLAN.md.
 */
#include "endorfun.h"

/* 0x00435668: the virtual keys for left, right, up, down; Endorfun.ini's "Cube Left" etc. */
/* 0x00435668 */ int key_map[4] EXE_DATA(0x00435668);

/* 0x00416560: set direction dir's key (0 left, 1 right, 2 up, 3 down); others are ignored */
void keymap_set(int dir, int key)
{
    switch (dir) {
    case 0:
        key_map[0] = key;
        break;
    case 1:
        key_map[1] = key;
        break;
    case 2:
        key_map[2] = key;
        break;
    case 3:
        key_map[3] = key;
        break;
    }
}

/* 0x004165b0: direction dir's key; any dir but 0-2 gives the down key */
int keymap_get(int dir)
{
    if (dir == 0)
        return key_map[0];
    if (dir == 1)
        return key_map[1];
    if (dir == 2)
        return key_map[2];
    return key_map[3];
}

/* 0x004165e0: the direction a key rolls the cube (0 left, 1 right, 2 up, 3 down), -1 for none.
 * While a direction has its arrow key, the number pad's 4, 6, 8 or 2 works as well. */
int keymap_direction(int key)
{
    if (key == key_map[0] || (key_map[0] == VK_LEFT && key == VK_NUMPAD4))
        return 0;
    if (key == key_map[1] || (key_map[1] == VK_RIGHT && key == VK_NUMPAD6))
        return 1;
    if (key == key_map[2] || (key_map[2] == VK_UP && key == VK_NUMPAD8))
        return 2;
    if (key == key_map[3] || (key_map[3] == VK_DOWN && key == VK_NUMPAD2))
        return 3;
    return -1;
}
