#include "display/fileViewer.h"
#include "display/layout.h"

#include <zephyr/fs/fs.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(fileViewer, LOG_LEVEL_INF);

#define MAX_FILE_PAGES        512
#define LINE_ENDING_LENGTH    2
#define PAGE_BUFFER_SIZE      (CONTENT_ROWS * (TEXT_COLUMNS + LINE_ENDING_LENGTH))
#define FIRST_PRINTABLE       ' '
#define LAST_PRINTABLE        '~'
#define UNPRINTABLE_CHARACTER '.'

static const char *filePath;
static size_t fileSize;
static size_t pageStarts[MAX_FILE_PAGES];
static size_t nextPageStart;
static int currentPage;
static char pageBuffer[PAGE_BUFFER_SIZE];

static int readPage() {
    struct fs_file_t file;
    fs_file_t_init(&file);

    int result = fs_open(&file, filePath, FS_O_READ);
    if (result != 0) {
        return result;
    }

    result = fs_seek(&file, pageStarts[currentPage], FS_SEEK_SET);
    if (result == 0) {
        result = fs_read(&file, pageBuffer, sizeof(pageBuffer));
    }

    fs_close(&file);
    return result;
}

static char toPrintable(char character) {
    if (character == '\t') {
        return ' ';
    }
    if (character < FIRST_PRINTABLE || character > LAST_PRINTABLE) {
        return UNPRINTABLE_CHARACTER;
    }
    return character;
}

static int copyLine(int position, int length, char *line) {
    int column = 0;
    while (position < length && column < TEXT_COLUMNS && pageBuffer[position] != '\n') {
        if (pageBuffer[position] != '\r') {
            line[column++] = toPrintable(pageBuffer[position]);
        }
        position++;
    }
    line[column] = '\0';

    if (position < length && pageBuffer[position] == '\r') {
        position++;
    }
    if (position < length && pageBuffer[position] == '\n') {
        position++;
    }
    return position;
}

static void showPage() {
    const int length = readPage();
    if (length < 0) {
        LOG_ERR("Failed to read %s: %d", filePath, length);
    }

    int position = 0;
    for (int row = 0; row < CONTENT_ROWS; row++) {
        char line[TEXT_COLUMNS + 1];
        position = copyLine(position, length, line);
        drawText(0, CONTENT_FIRST_ROW + row, TEXT_COLUMNS, line);
    }
    nextPageStart = pageStarts[currentPage] + position;

    if (length < 0) {
        drawText(0, CONTENT_FIRST_ROW, TEXT_COLUMNS, "Cannot read this file");
    } else if (fileSize == 0) {
        drawText(0, CONTENT_FIRST_ROW, TEXT_COLUMNS, "Empty file");
    }
}

void openFile(const char *path, size_t size) {
    filePath = path;
    fileSize = size;
    currentPage = 0;
    pageStarts[0] = 0;
    showPage();
}

void showPreviousFilePage() {
    if (currentPage == 0) {
        return;
    }

    currentPage--;
    showPage();
}

void showNextFilePage() {
    const bool pageWasRead = nextPageStart > pageStarts[currentPage];
    if (!pageWasRead || nextPageStart >= fileSize || currentPage + 1 >= MAX_FILE_PAGES) {
        return;
    }

    currentPage++;
    pageStarts[currentPage] = nextPageStart;
    showPage();
}
