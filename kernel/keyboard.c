#include "keyboard.h"
#include "io.h"

#define QUEUE_CAPACITY 64u

_Static_assert(
    QUEUE_CAPACITY > 1u && (QUEUE_CAPACITY & (QUEUE_CAPACITY - 1u)) == 0,
    "queue capacity must be a power of two greater than one"
);
_Static_assert(QUEUE_CAPACITY <= UINT8_MAX + 1u, "queue indices must fit in uint8_t");

static volatile uint8_t queue[QUEUE_CAPACITY];
static volatile uint8_t head = 0;
static volatile uint8_t tail = 0;

static const char unshifted[128] = {
    [0x02] = '1',
    [0x03] = '2',
    [0x04] = '3',
    [0x05] = '4',
    [0x06] = '5',
    [0x07] = '6',
    [0x08] = '7',
    [0x09] = '8',
    [0x0A] = '9',
    [0x0B] = '0',
    [0x0C] = '-',
    [0x0D] = '=',
    [0x0E] = '\b',
    [0x10] = 'q',
    [0x11] = 'w',
    [0x12] = 'e',
    [0x13] = 'r',
    [0x14] = 't',
    [0x15] = 'y',
    [0x16] = 'u',
    [0x17] = 'i',
    [0x18] = 'o',
    [0x19] = 'p',
    [0x1A] = '[',
    [0x1B] = ']',
    [0x1C] = '\n',
    [0x1E] = 'a',
    [0x1F] = 's',
    [0x20] = 'd',
    [0x21] = 'f',
    [0x22] = 'g',
    [0x23] = 'h',
    [0x24] = 'j',
    [0x25] = 'k',
    [0x26] = 'l',
    [0x27] = ';',
    [0x28] = '\'',
    [0x29] = '`',
    [0x2B] = '\\',
    [0x2C] = 'z',
    [0x2D] = 'x',
    [0x2E] = 'c',
    [0x2F] = 'v',
    [0x30] = 'b',
    [0x31] = 'n',
    [0x32] = 'm',
    [0x33] = ',',
    [0x34] = '.',
    [0x35] = '/',
    [0x39] = ' ',
};

static const char shifted[128] = {
    [0x02] = '!',
    [0x03] = '@',
    [0x04] = '#',
    [0x05] = '$',
    [0x06] = '%',
    [0x07] = '^',
    [0x08] = '&',
    [0x09] = '*',
    [0x0A] = '(',
    [0x0B] = ')',
    [0x0C] = '_',
    [0x0D] = '+',
    [0x1A] = '{',
    [0x1B] = '}',
    [0x27] = ':',
    [0x28] = '"',
    [0x29] = '~',
    [0x2B] = '|',
    [0x33] = '<',
    [0x34] = '>',
    [0x35] = '?',
};

void keyboard_on_irq(void) {
    uint8_t status = inb(0x64);
    if (!(status & 1)) {
        return;
    }

    uint8_t scancode = inb(0x60);
    uint8_t next_head = (head + 1u) & (QUEUE_CAPACITY - 1u);
    if (next_head == tail) {
        return;
    }

    queue[head] = scancode;
    head = next_head;
}

static bool keyboard_read_scancode(uint8_t *out) {
    if (head == tail) {
        return false;
    }

    *out = queue[tail];
    tail = (tail + 1u) & (QUEUE_CAPACITY - 1u);
    return true;
}

bool keyboard_read_key(int *out) {
    static uint64_t bytes_to_skip = 0;
    static bool extended = false;
    static bool left_shift = false;
    static bool right_shift = false;
    static bool caps_lock = false;
    static bool caps_lock_down = false;
    uint8_t scancode;

    while (keyboard_read_scancode(&scancode)) {
        if (bytes_to_skip > 0) {
            --bytes_to_skip;
            continue;
        }

        if (extended) {
            extended = false;
            switch (scancode) {
            case 0x4B: {
                *out = KEY_LEFT;
                return true;
            }
            case 0x4D: {
                *out = KEY_RIGHT;
                return true;
            }
            case 0x53: {
                *out = KEY_DELETE;
                return true;
            }
            }
            continue;
        }

        switch (scancode) {
        case 0xE0: {
            extended = true;
            continue;
        }
        case 0xE1: {
            bytes_to_skip = 5;
            continue;
        }
        case 0x2A: {
            left_shift = true;
            continue;
        }
        case 0xAA: {
            left_shift = false;
            continue;
        }
        case 0x36: {
            right_shift = true;
            continue;
        }
        case 0xB6: {
            right_shift = false;
            continue;
        }
        case 0x3A: {
            if (!caps_lock_down) {
                caps_lock = !caps_lock;
                caps_lock_down = true;
            }
            continue;
        }
        case 0xBA: {
            caps_lock_down = false;
            continue;
        }
        }
        if (scancode & 0x80) {
            continue;
        }

        char c = unshifted[scancode];
        if (c == '\0') {
            continue;
        }
        bool shift = left_shift || right_shift;
        if (c >= 'a' && c <= 'z' && shift != caps_lock) {
            c = 'A' + (c - 'a');
        }
        if (shift && shifted[scancode] != '\0') {
            c = shifted[scancode];
        }

        *out = c;
        return true;
    }

    return false;
}

bool keyboard_read_char(uint8_t *out) {
    int key;
    while (keyboard_read_key(&key)) {
        if (key >= 0 && key <= 0x7f) {
            *out = (uint8_t)key;
            return true;
        }
    }
    return false;
}
