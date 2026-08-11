#include "GamerSection.h"

namespace
{
    HWND g_parent = nullptr;
    HWND g_gamerPanel = nullptr;
}


// ============================================================
// Create Gamer Section
// ============================================================

bool GamerSection_Create(HWND parent)
{
    g_parent = parent;

    g_gamerPanel = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"STATIC",
        L"",
        WS_CHILD,
        14,
        70,
        900,
        450,
        parent,
        nullptr,
        nullptr,
        nullptr
    );

    if (!g_gamerPanel)
        return false;

    return true;
}


// ============================================================
// Show Gamer Section
// ============================================================

void GamerSection_Show()
{
    if (g_gamerPanel)
    {
        ShowWindow(
            g_gamerPanel,
            SW_SHOW
        );
    }
}


// ============================================================
// Hide Gamer Section
// ============================================================

void GamerSection_Hide()
{
    if (g_gamerPanel)
    {
        ShowWindow(
            g_gamerPanel,
            SW_HIDE
        );
    }
}


// ============================================================
// Resize Gamer Section
// ============================================================

void GamerSection_Resize(
    int width,
    int height)
{
    if (!g_gamerPanel)
        return;

    MoveWindow(
        g_gamerPanel,
        14,
        70,
        width - 28,
        height - 110,
        TRUE
    );
}