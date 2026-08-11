#pragma once

#include <windows.h>

// Creates the Gamer section as a child of the main window.
bool GamerSection_Create(HWND parent);

// Shows or hides the Gamer section.
void GamerSection_Show(bool show);

// Refreshes the controller list immediately.
void GamerSection_Refresh();

// Changes the label used for SDL enumeration. For example,
// GamerSection_SetSdlEnumeration("Pad-", 1) displays Pad-1, Pad-2, ...
// for the connected controllers.
void GamerSection_SetSdlEnumeration(const char* prefix, int firstIndex);

// Resizes the Gamer section to the supplied client rectangle.
void GamerSection_Resize(int x, int y, int width, int height);

// Destroys the Gamer section.
void GamerSection_Destroy();
