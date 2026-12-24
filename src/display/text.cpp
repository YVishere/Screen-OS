#include "display/text.h"

#include <zephyr/display/cfb.h>
#include <zephyr/sys/util.h>

#define BITS_PER_BYTE          8
#define BYTES_PER_GLYPH_COLUMN (FONT_HEIGHT / BITS_PER_BYTE)
#define BYTES_PER_GLYPH        (FONT_WIDTH * BYTES_PER_GLYPH_COLUMN)
#define UNSUPPORTED_CHARACTER  '?'

static uint16_t textPixels[SCREEN_WIDTH * FONT_HEIGHT] __aligned(4);

static const struct cfb_font *findFont() {
    STRUCT_SECTION_FOREACH(cfb_font, font) {
        if (font->width == FONT_WIDTH && font->height == FONT_HEIGHT) {
            return font;
        }
    }
    return nullptr;
}

static const struct cfb_font *const textFont = findFont();

static const uint8_t *findGlyph(char character) {
    uint8_t code = character;
    if (code < textFont->first_char || code > textFont->last_char) {
        code = UNSUPPORTED_CHARACTER;
    }
    return (const uint8_t *)textFont->data + (code - textFont->first_char) * BYTES_PER_GLYPH;
}

static void renderCharacter(char character, int column, int columnCount) {
    const uint8_t *glyph = findGlyph(character);
    const int rowWidth = columnCount * FONT_WIDTH;

    for (int x = 0; x < FONT_WIDTH; x++) {
        for (int y = 0; y < FONT_HEIGHT; y++) {
            const uint8_t glyphByte = glyph[x * BYTES_PER_GLYPH_COLUMN + y / BITS_PER_BYTE];
            const bool isLit = glyphByte & BIT(y % BITS_PER_BYTE);
            textPixels[y * rowWidth + column * FONT_WIDTH + x] = isLit ? TFT_WHITE : TFT_BLACK;
        }
    }
}

void drawText(int column, int row, int columnCount, const char *text) {
    for (int i = 0; i < columnCount; i++) {
        renderCharacter(*text ? *text++ : ' ', i, columnCount);
    }

    drawPixels(column * FONT_WIDTH, row * FONT_HEIGHT, columnCount * FONT_WIDTH, FONT_HEIGHT, textPixels);
}
