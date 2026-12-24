#ifndef FILE_VIEWER_H
#define FILE_VIEWER_H

#include <stddef.h>

void openFile(const char *path, size_t size);
void showPreviousFilePage();
void showNextFilePage();

#endif
