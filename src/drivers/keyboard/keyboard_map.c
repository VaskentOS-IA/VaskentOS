/* VaskentOS v1.7.0 */
#include <drivers/keyboard/keyboard.h>

static int shift_down = 0;

static const char normal_map[] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's',
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
    'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

static const char shift_map[] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0, 'A', 'S',
    'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

char keyboard_translate(uint8_t scancode) {
    if (scancode == 0x2A || scancode == 0x36) {
        shift_down = 1;
        return 0;
    }
    if (scancode == 0xAA || scancode == 0xB6) {
        shift_down = 0;
        return 0;
    }
    if (scancode & 0x80) {
        return 0;
    }
    if (scancode >= sizeof(normal_map)) {
        return 0;
    }
    return shift_down ? shift_map[scancode] : normal_map[scancode];
}
