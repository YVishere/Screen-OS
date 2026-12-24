#ifndef TEXT_H
#define TEXT_H

#include "display/display.h"

#define FONT_WIDTH   10
#define FONT_HEIGHT  16
#define TEXT_COLUMNS (SCREEN_WIDTH / FONT_WIDTH)
#define TEXT_ROWS    (SCREEN_HEIGHT / FONT_HEIGHT)

void drawText(int column, int row, int columnCount, const char *text);

#endif
