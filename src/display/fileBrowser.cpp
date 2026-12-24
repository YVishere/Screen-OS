#include "display/fileBrowser.h"
#include "SD_intf.h"
#include "display/fileViewer.h"
#include "display/layout.h"
#include "inputs.h"

#include <stdio.h>
#include <string.h>

#include <zephyr/fs/fs.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(fileBrowser, LOG_LEVEL_INF);

#define MAX_PATH_LENGTH 512
#define MARKER_COLUMN   0
#define MARKER_COLUMNS  1
#define NAME_COLUMN     2
#define NAME_COLUMNS    (TEXT_COLUMNS - NAME_COLUMN)

static const char *rootPath;
static char currentPath[MAX_PATH_LENGTH];
static struct fs_dirent entriesOnPage[CONTENT_ROWS];
static int entriesOnPageCount;
static int entryCount;
static int selectedEntry;
static bool isViewingFile;

static int selectedRow() {
    return selectedEntry % CONTENT_ROWS;
}

static int selectedPage() {
    return selectedEntry / CONTENT_ROWS;
}

static int loadSelectedPage() {
    entriesOnPageCount = 0;
    entryCount = 0;

    struct fs_dir_t directory;
    fs_dir_t_init(&directory);

    int error = fs_opendir(&directory, currentPath);
    if (error) {
        return error;
    }

    struct fs_dirent entry;
    while ((error = fs_readdir(&directory, &entry)) == 0 && entry.name[0] != '\0') {
        if (entryCount / CONTENT_ROWS == selectedPage()) {
            entriesOnPage[entriesOnPageCount++] = entry;
        }
        entryCount++;
    }

    fs_closedir(&directory);
    return error;
}

static void drawHeaderAndFooter(const char *footer) {
    const size_t pathLength = strlen(currentPath);
    const char *visiblePath = currentPath;
    if (pathLength > PATH_COLUMNS) {
        visiblePath += pathLength - PATH_COLUMNS;
    }

    drawText(0, HEADER_ROW, PATH_COLUMNS, visiblePath);
    drawText(0, FOOTER_ROW, TEXT_COLUMNS, footer);
}

static void drawMarker(const char *marker) {
    drawText(MARKER_COLUMN, CONTENT_FIRST_ROW + selectedRow(), MARKER_COLUMNS, marker);
}

static void drawEntries() {
    for (int row = 0; row < CONTENT_ROWS; row++) {
        char line[TEXT_COLUMNS + 1] = "";
        if (row < entriesOnPageCount) {
            const struct fs_dirent &entry = entriesOnPage[row];
            snprintf(line, sizeof(line), "  %.*s%s", NAME_COLUMNS - 1, entry.name,
                     entry.type == FS_DIR_ENTRY_DIR ? "/" : "");
        }
        drawText(0, CONTENT_FIRST_ROW + row, TEXT_COLUMNS, line);
    }
}

static void showDirectory() {
    const int error = loadSelectedPage();
    if (error) {
        LOG_ERR("Failed to read %s: %d", currentPath, error);
    }

    drawHeaderAndFooter("OK: open   BACK: previous folder");
    drawEntries();

    if (entriesOnPageCount > 0) {
        drawMarker(">");
    } else {
        drawText(NAME_COLUMN, CONTENT_FIRST_ROW, NAME_COLUMNS, error ? "Cannot read SD card" : "Empty folder");
    }
}

static void selectEntry(int entry) {
    if (entry < 0 || entry >= entryCount) {
        return;
    }

    const int previousPage = selectedPage();
    drawMarker(" ");
    selectedEntry = entry;

    if (selectedPage() == previousPage) {
        drawMarker(">");
    } else {
        showDirectory();
    }
}

static bool appendToPath(const char *name) {
    const size_t pathLength = strlen(currentPath);
    const size_t freeSpace = sizeof(currentPath) - pathLength;

    if ((size_t)snprintf(currentPath + pathLength, freeSpace, "/%s", name) >= freeSpace) {
        currentPath[pathLength] = '\0';
        LOG_ERR("Path is too long");
        return false;
    }
    return true;
}

static void openSelectedEntry() {
    if (selectedRow() >= entriesOnPageCount) {
        return;
    }

    const struct fs_dirent &entry = entriesOnPage[selectedRow()];
    if (!appendToPath(entry.name)) {
        return;
    }

    if (entry.type == FS_DIR_ENTRY_DIR) {
        selectedEntry = 0;
        showDirectory();
    } else {
        isViewingFile = true;
        drawHeaderAndFooter("UP/DOWN: change page   BACK: close file");
        openFile(currentPath, entry.size);
    }
}

static void goBack() {
    if (strcmp(currentPath, rootPath) == 0) {
        return;
    }

    *strrchr(currentPath, '/') = '\0';

    if (isViewingFile) {
        isViewingFile = false;
    } else {
        selectedEntry = 0;
    }
    showDirectory();
}

static void handleNavigationEvent(NavigationEvent event) {
    switch (event) {
    case NAVIGATE_UP:
        isViewingFile ? showPreviousFilePage() : selectEntry(selectedEntry - 1);
        break;
    case NAVIGATE_DOWN:
        isViewingFile ? showNextFilePage() : selectEntry(selectedEntry + 1);
        break;
    case NAVIGATE_SELECT:
        if (!isViewingFile) {
            openSelectedEntry();
        }
        break;
    case NAVIGATE_BACK:
        goBack();
        break;
    }
}

void startFileBrowser() {
    fillScreen(TFT_BLACK);

    rootPath = getSdMountPoint();
    if (rootPath == nullptr) {
        drawText(0, HEADER_ROW, PATH_COLUMNS, "No SD card");
        return;
    }

    snprintf(currentPath, sizeof(currentPath), "%s", rootPath);
    showDirectory();
}

void updateFileBrowser() {
    NavigationEvent event;
    if (rootPath != nullptr && getNavigationEvent(event)) {
        handleNavigationEvent(event);
    }
}
