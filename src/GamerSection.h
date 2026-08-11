#pragma once

#include <windows.h>

// Create the Gamer Section UI
bool GamerSection_Create(HWND parent);

// Show the Gamer Section
void GamerSection_Show();

// Hide the Gamer Section
void GamerSection_Hide();

// Resize the Gamer Section
void GamerSection_Resize(int width, int height);