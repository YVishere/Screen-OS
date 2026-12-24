#ifndef INPUTS_H
#define INPUTS_H

enum NavigationEvent {
    NAVIGATE_UP,
    NAVIGATE_DOWN,
    NAVIGATE_SELECT,
    NAVIGATE_BACK
};

void startInputThreads();
bool getNavigationEvent(NavigationEvent &event);

#endif
