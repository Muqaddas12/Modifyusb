#include <windows.h>
#include <commctrl.h>

#include <SDL3/SDL.h>

#include "GamerSection.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_map>

namespace
{
    HWND g_parent = nullptr;
    HWND g_window = nullptr;
    HWND g_list = nullptr;

    bool g_sdlInitialized = false;
    bool g_refreshing = false;

    constexpr UINT_PTR TIMER_REFRESH = 1001;
    constexpr UINT TIMER_REFRESH_INTERVAL_MS = 500;
    constexpr int IdControllerList = 1101;
    constexpr int LocationChoiceCount = 6;
    constexpr int LocationComboDropHeight = 160;

    std::string g_sdlEnumerationPrefix = "SDL-";
    int g_sdlEnumerationStart = 0;

    HWND g_locationCombo = nullptr;
    int g_locationComboRow = -1;
    SDL_JoystickID g_locationComboJoystickId = 0;
    std::unordered_map<std::string, int> g_locationAssignments;
    std::unordered_map<SDL_JoystickID, int> g_playerIndexAttempts;

    void RefreshControllers();
    void CloseLocationEditor(bool commit);

    // ------------------------------------------------------------
    // UTF-8 -> UTF-16
    // ------------------------------------------------------------

    std::wstring ToWide(const std::string& value)
    {
        if (value.empty())
            return {};

        const int size = MultiByteToWideChar(
            CP_UTF8,
            0,
            value.c_str(),
            -1,
            nullptr,
            0);

        if (size <= 0)
            return {};

        std::wstring result(size, L'\0');

        MultiByteToWideChar(
            CP_UTF8,
            0,
            value.c_str(),
            -1,
            result.data(),
            size);

        if (!result.empty() && result.back() == L'\0')
            result.pop_back();

        return result;
    }

    // ------------------------------------------------------------
    // Check PS3 controller
    // ------------------------------------------------------------

    bool IsPS3Controller(SDL_JoystickID joystickId)
    {
        const char* name =
            SDL_GetJoystickNameForID(joystickId);

        if (name)
        {
            std::string n = name;

            if (n.find("PLAYSTATION(R)3") != std::string::npos ||
                n.find("PlayStation 3") != std::string::npos ||
                n.find("PS3") != std::string::npos ||
                n.find("Wireless Controller") != std::string::npos)
            {
                return true;
            }
        }

        const int vendor =
            SDL_GetJoystickVendorForID(joystickId);

        const int product =
            SDL_GetJoystickProductForID(joystickId);

        // Sony
        if (vendor == 0x054C)
            return true;

        // Sony PS3 commonly used PID
        if (vendor == 0x054C &&
            product == 0x0268)
        {
            return true;
        }

        return false;
    }

    // ------------------------------------------------------------
    // Controller name
    // ------------------------------------------------------------

    std::string GetControllerName(SDL_JoystickID joystickId)
    {
        const char* name =
            SDL_GetJoystickNameForID(joystickId);

        if (name && name[0] != '\0')
            return name;

        return "PlayStation 3 Controller";
    }

    // ------------------------------------------------------------
    // VID:PID
    // ------------------------------------------------------------

    std::string GetVidPid(SDL_JoystickID joystickId)
    {
        const int vendor =
            SDL_GetJoystickVendorForID(joystickId);

        const int product =
            SDL_GetJoystickProductForID(joystickId);

        char buffer[32]{};

        if (vendor > 0 && product > 0)
        {
            std::snprintf(
                buffer,
                sizeof(buffer),
                "%04X:%04X",
                static_cast<unsigned int>(vendor),
                static_cast<unsigned int>(product));

            return buffer;
        }

        return "Unknown";
    }

    // ------------------------------------------------------------
    // SDL Instance ID
    // ------------------------------------------------------------

    std::string GetInstanceId(SDL_JoystickID joystickId)
    {
        char buffer[64]{};

        std::snprintf(
            buffer,
            sizeof(buffer),
            "%lld",
            static_cast<long long>(joystickId));

        return buffer;
    }

    std::string GetControllerAssignmentKey(
        SDL_JoystickID joystickId)
    {
        const char* path =
            SDL_GetJoystickPathForID(joystickId);

        if (path && path[0] != '\0')
            return std::string("path:") + path;

        return
            "fallback:" +
            GetVidPid(joystickId) +
            "|" +
            GetControllerName(joystickId);
    }

    bool TryGetAssignedSdlIndex(
        SDL_JoystickID joystickId,
        int& assignedIndex)
    {
        const std::string key =
            GetControllerAssignmentKey(joystickId);

        const auto assignment =
            g_locationAssignments.find(key);

        if (assignment == g_locationAssignments.end())
            return false;

        assignedIndex =
            assignment->second;

        return true;
    }

    int GetAssignedSdlIndex(
        SDL_JoystickID joystickId,
        int defaultIndex)
    {
        int assignedIndex = 0;

        if (TryGetAssignedSdlIndex(
                joystickId,
                assignedIndex))
        {
            return assignedIndex;
        }

        return defaultIndex;
    }

    bool TryApplySdlPlayerIndex(
        SDL_JoystickID joystickId,
        int playerIndex,
        bool force)
    {
        const auto previousAttempt =
            g_playerIndexAttempts.find(joystickId);

        if (!force &&
            previousAttempt != g_playerIndexAttempts.end() &&
            previousAttempt->second == playerIndex)
        {
            return true;
        }

        g_playerIndexAttempts[joystickId] =
            playerIndex;

        SDL_Joystick* joystick =
            SDL_GetJoystickFromID(joystickId);

        bool openedHere = false;

        if (!joystick)
        {
            joystick =
                SDL_OpenJoystick(joystickId);

            openedHere =
                joystick != nullptr;
        }

        if (!joystick)
            return false;

        const bool applied =
            SDL_SetJoystickPlayerIndex(
                joystick,
                playerIndex);

        if (openedHere)
        {
            SDL_CloseJoystick(
                joystick);
        }

        return applied;
    }

    // ------------------------------------------------------------
    // Clear list
    // ------------------------------------------------------------

    void ClearList()
    {
        if (g_list)
            ListView_DeleteAllItems(g_list);
    }

    // ------------------------------------------------------------
    // Add controller
    // ------------------------------------------------------------

    void AddController(
        int enumerationIndex,
        SDL_JoystickID joystickId)
    {
        if (!g_list)
            return;

        const std::string name =
            GetControllerName(joystickId);

        const std::string vidPid =
            GetVidPid(joystickId);

        const std::string instanceId =
            GetInstanceId(joystickId);

        const int sdlIndex =
            GetAssignedSdlIndex(
                joystickId,
                g_sdlEnumerationStart + enumerationIndex);

        int assignedIndex = 0;

        if (TryGetAssignedSdlIndex(
                joystickId,
                assignedIndex))
        {
            TryApplySdlPlayerIndex(
                joystickId,
                assignedIndex,
                false);
        }

        const std::string sdlLocation =
            g_sdlEnumerationPrefix +
            std::to_string(
                sdlIndex);

        const std::string state =
            "Connected";

        LVITEMW item{};

        item.mask =
            LVIF_TEXT |
            LVIF_PARAM;

        item.iItem =
            ListView_GetItemCount(g_list);

        const std::wstring wideName =
            ToWide(name);

        item.pszText =
            const_cast<wchar_t*>(
                wideName.c_str());

        // Store the SDL joystick ID so the dropdown can update this row even
        // when automatic refresh changes the row order.
        item.lParam =
            static_cast<LPARAM>(joystickId);

        const int row =
            ListView_InsertItem(
                g_list,
                &item);

        if (row < 0)
            return;

        const std::wstring wideSDL =
            ToWide(sdlLocation);

        const std::wstring wideVidPid =
            ToWide(vidPid);

        const std::wstring wideInstance =
            ToWide(instanceId);

        const std::wstring wideState =
            ToWide(state);

        ListView_SetItemText(
            g_list,
            row,
            1,
            const_cast<wchar_t*>(
                wideSDL.c_str()));

        ListView_SetItemText(
            g_list,
            row,
            2,
            const_cast<wchar_t*>(
                wideVidPid.c_str()));

        ListView_SetItemText(
            g_list,
            row,
            3,
            const_cast<wchar_t*>(
                wideInstance.c_str()));

        ListView_SetItemText(
            g_list,
            row,
            4,
            const_cast<wchar_t*>(
                wideState.c_str()));
    }

    // ------------------------------------------------------------
    // Refresh controllers
    // ------------------------------------------------------------

    void RefreshControllers()
    {
        if (!g_list ||
            !g_sdlInitialized)
        {
            return;
        }

        if (g_refreshing)
            return;

        if (g_locationCombo)
            return;

        g_refreshing = true;

        // Do not leave an editor positioned over a row that is about to be
        // removed and rebuilt.
        CloseLocationEditor(false);

        // SDL updates its hot-plug device list while pumping events. Without
        // this call, SDL_GetJoysticks() can continue returning a stale list.
        SDL_PumpEvents();

        ClearList();

        int joystickCount = 0;

        SDL_JoystickID* joysticks =
            SDL_GetJoysticks(&joystickCount);

        if (joysticks)
        {
            int enumerationIndex = 0;

            for (int i = 0;
                 i < joystickCount;
                 ++i)
            {
                const SDL_JoystickID id =
                    joysticks[i];

                if (!IsPS3Controller(id))
                    continue;

                AddController(
                    enumerationIndex,
                    id);

                ++enumerationIndex;
            }

            SDL_free(joysticks);
        }

        g_refreshing = false;
    }

    // ------------------------------------------------------------
    // SDL location dropdown
    // ------------------------------------------------------------

    void CloseLocationEditor(bool commit)
    {
        if (!g_locationCombo)
            return;

        HWND combo = g_locationCombo;
        const SDL_JoystickID joystickId =
            g_locationComboJoystickId;

        int selection =
            static_cast<int>(
                SendMessageW(
                    combo,
                    CB_GETCURSEL,
                    0,
                    0));

        g_locationCombo = nullptr;
        g_locationComboRow = -1;
        g_locationComboJoystickId = 0;

        DestroyWindow(combo);

        if (commit &&
            selection >= 0 &&
            selection < LocationChoiceCount)
        {
            g_locationAssignments[
                GetControllerAssignmentKey(
                    joystickId)] = selection;

            TryApplySdlPlayerIndex(
                joystickId,
                selection,
                true);
        }
    }

    void CommitLocationEdit()
    {
        if (!g_locationCombo)
            return;

        CloseLocationEditor(true);
        RefreshControllers();
    }

    void RepositionLocationEditor()
    {
        if (!g_locationCombo ||
            !g_list ||
            g_locationComboRow < 0)
        {
            return;
        }

        RECT rect{};

        if (!ListView_GetSubItemRect(
                g_list,
                g_locationComboRow,
                1,
                LVIR_BOUNDS,
                &rect))
        {
            return;
        }

        POINT points[2]{
            { rect.left, rect.top },
            { rect.right, rect.bottom }
        };

        MapWindowPoints(
            g_list,
            g_window,
            points,
            2);

        MoveWindow(
            g_locationCombo,
            points[0].x,
            points[0].y,
            std::max(20, static_cast<int>(points[1].x - points[0].x)),
            LocationComboDropHeight,
            TRUE);
    }

    void BeginLocationEdit(int row)
    {
        if (!g_list ||
            !g_window ||
            row < 0 ||
            row >= ListView_GetItemCount(g_list))
        {
            return;
        }

        // Commit the previous row if the user clicks another row.
        CloseLocationEditor(true);

        LVITEMW item{};
        item.mask = LVIF_PARAM;
        item.iItem = row;

        if (!ListView_GetItem(g_list, &item))
            return;

        const SDL_JoystickID joystickId =
            static_cast<SDL_JoystickID>(item.lParam);

        RECT rect{};

        if (!ListView_GetSubItemRect(
                g_list,
                row,
                1,
                LVIR_BOUNDS,
                &rect))
        {
            return;
        }

        POINT points[2]{
            { rect.left, rect.top },
            { rect.right, rect.bottom }
        };

        MapWindowPoints(
            g_list,
            g_window,
            points,
            2);

        g_locationCombo =
            CreateWindowExW(
                0,
                WC_COMBOBOXW,
                L"",
                WS_CHILD |
                WS_VISIBLE |
                WS_VSCROLL |
                CBS_DROPDOWNLIST,
                points[0].x,
                points[0].y,
                std::max(20, static_cast<int>(points[1].x - points[0].x)),
                LocationComboDropHeight,
                g_window,
                nullptr,
                GetModuleHandleW(nullptr),
                nullptr);

        if (!g_locationCombo)
            return;

        for (int choice = 1;
             choice <= LocationChoiceCount;
             ++choice)
        {
            const std::wstring label =
                std::to_wstring(choice);

            SendMessageW(
                g_locationCombo,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(
                    label.c_str()));
        }

        const int currentIndex =
            std::clamp(
                GetAssignedSdlIndex(
                    joystickId,
                    g_sdlEnumerationStart + row),
                0,
                LocationChoiceCount - 1);

        SendMessageW(
            g_locationCombo,
            CB_SETCURSEL,
            currentIndex,
            0);

        g_locationComboRow = row;
        g_locationComboJoystickId = joystickId;

        SetFocus(g_locationCombo);

        SendMessageW(
            g_locationCombo,
            CB_SHOWDROPDOWN,
            TRUE,
            0);
    }

    // ------------------------------------------------------------
    // Resize
    // ------------------------------------------------------------

    void ResizeInternal(
        int x,
        int y,
        int width,
        int height)
    {
        if (!g_window)
            return;

        width =
            std::max(100, width);

        height =
            std::max(100, height);

        MoveWindow(
            g_window,
            x,
            y,
            width,
            height,
            TRUE);
    }

    // ------------------------------------------------------------
    // Gamer window procedure
    // ------------------------------------------------------------

    LRESULT CALLBACK GamerProc(
        HWND window,
        UINT message,
        WPARAM wParam,
        LPARAM lParam)
    {
        switch (message)
        {
        case WM_CREATE:
        {
            g_list =
                CreateWindowExW(
                    WS_EX_CLIENTEDGE,
                    WC_LISTVIEWW,
                    L"",
                    WS_CHILD |
                    WS_VISIBLE |
                    LVS_REPORT |
                    LVS_SINGLESEL |
                    WS_TABSTOP,
                    20,
                    70,
                    800,
                    400,
                    window,
                    reinterpret_cast<HMENU>(
                        IdControllerList),
                    GetModuleHandleW(nullptr),
                    nullptr);

            if (!g_list)
                return -1;

            ListView_SetExtendedListViewStyle(
                g_list,
                LVS_EX_FULLROWSELECT |
                LVS_EX_GRIDLINES |
                LVS_EX_DOUBLEBUFFER);

            // ----------------------------------------------------
            // Columns
            // ----------------------------------------------------

            LVCOLUMNW column{};

            column.mask =
                LVCF_TEXT |
                LVCF_WIDTH;

            column.pszText =
                const_cast<wchar_t*>(
                    L"Controller");

            column.cx = 300;

            ListView_InsertColumn(
                g_list,
                0,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"SDL Location (click)");

            column.cx = 150;

            ListView_InsertColumn(
                g_list,
                1,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"VID:PID");

            column.cx = 120;

            ListView_InsertColumn(
                g_list,
                2,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"Instance ID");

            column.cx = 140;

            ListView_InsertColumn(
                g_list,
                3,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"State");

            column.cx = 120;

            ListView_InsertColumn(
                g_list,
                4,
                &column);

            RefreshControllers();

            SetTimer(
                window,
                TIMER_REFRESH,
                TIMER_REFRESH_INTERVAL_MS,
                nullptr);

            return 0;
        }

        case WM_COMMAND:
        {
            if (g_locationCombo &&
                reinterpret_cast<HWND>(lParam) == g_locationCombo)
            {
                const UINT notification =
                    HIWORD(wParam);

                if (notification == CBN_SELENDOK ||
                    notification == CBN_KILLFOCUS)
                {
                    CommitLocationEdit();
                    return 0;
                }
            }

            break;
        }

        case WM_SIZE:
        {
            if (g_list)
            {
                const int width =
                    static_cast<int>(
                        LOWORD(lParam));

                const int height =
                    static_cast<int>(
                        HIWORD(lParam));

                MoveWindow(
                    g_list,
                    20,
                    70,
                    std::max(100, width - 40),
                    std::max(100, height - 90),
                    TRUE);
            }

            RepositionLocationEditor();

            return 0;
        }

        case WM_VSCROLL:
        {
            RepositionLocationEditor();
            return 0;
        }

        case WM_NOTIFY:
        {
            const auto* notification =
                reinterpret_cast<const NMHDR*>(lParam);

            if (notification &&
                notification->idFrom == IdControllerList &&
                notification->code == NM_CLICK)
            {
                const auto* click =
                    reinterpret_cast<const NMITEMACTIVATE*>(lParam);

                if (click->iItem >= 0 &&
                    click->iSubItem == 1)
                {
                    BeginLocationEdit(click->iItem);
                    return 0;
                }
            }

            break;
        }

        case WM_TIMER:
        {
            if (wParam == TIMER_REFRESH)
            {
                RefreshControllers();
            }

            return 0;
        }

        case WM_DEVICECHANGE:
        {
            SetTimer(
                window,
                TIMER_REFRESH,
                TIMER_REFRESH_INTERVAL_MS,
                nullptr);

            return 0;
        }

        case WM_DESTROY:
        {
            KillTimer(
                window,
                TIMER_REFRESH);

            CloseLocationEditor(false);
            g_locationAssignments.clear();
            g_playerIndexAttempts.clear();

            g_list = nullptr;

            return 0;
        }

        default:
            break;
        }

        return DefWindowProcW(
            window,
            message,
            wParam,
            lParam);
    }

} // namespace


// ============================================================
// Public GamerSection API
// ============================================================

bool GamerSection_Create(HWND parent)
{
    if (!parent)
        return false;

    g_parent = parent;

    // --------------------------------------------------------
    // SDL initialization
    // --------------------------------------------------------

    if (!SDL_Init(SDL_INIT_JOYSTICK))
    {
        MessageBoxW(
            parent,
            ToWide(
                std::string("SDL initialization failed: ") +
                SDL_GetError()).c_str(),
            L"SDL Error",
            MB_ICONERROR | MB_OK);

        return false;
    }

    g_sdlInitialized = true;

    // --------------------------------------------------------
    // Register window class
    // --------------------------------------------------------

    static bool registered = false;

    if (!registered)
    {
        WNDCLASSW wc{};

        wc.hInstance =
            GetModuleHandleW(nullptr);

        wc.lpfnWndProc =
            GamerProc;

        wc.lpszClassName =
            L"UsbPortToggleGamerSection";

        wc.hCursor =
            LoadCursorW(
                nullptr,
                IDC_ARROW);

        wc.hbrBackground =
            reinterpret_cast<HBRUSH>(
                COLOR_WINDOW + 1);

        if (!RegisterClassW(&wc))
        {
            const DWORD error =
                GetLastError();

            if (error != ERROR_CLASS_ALREADY_EXISTS)
            {
                SDL_Quit();

                g_sdlInitialized = false;

                return false;
            }
        }

        registered = true;
    }

    // --------------------------------------------------------
    // Create Gamer child window
    // --------------------------------------------------------

    g_window =
        CreateWindowExW(
            0,
            L"UsbPortToggleGamerSection",
            L"",
            WS_CHILD |
            WS_VISIBLE |
            WS_CLIPCHILDREN |
            WS_CLIPSIBLINGS,
            0,
            0,
            100,
            100,
            parent,
            nullptr,
            GetModuleHandleW(nullptr),
            nullptr);

    if (!g_window)
    {
        SDL_Quit();

        g_sdlInitialized = false;

        return false;
    }

    return true;
}


// ------------------------------------------------------------

void GamerSection_Show(bool show)
{
    if (!g_window)
        return;

    ShowWindow(
        g_window,
        show ? SW_SHOW : SW_HIDE);

    if (show)
    {
        RefreshControllers();

        InvalidateRect(
            g_window,
            nullptr,
            TRUE);
    }
}


// ------------------------------------------------------------

void GamerSection_Refresh()
{
    RefreshControllers();
}


// ------------------------------------------------------------

void GamerSection_SetSdlEnumeration(
    const char* prefix,
    int firstIndex)
{
    g_sdlEnumerationPrefix =
        (prefix && prefix[0] != '\0') ? prefix : "SDL-";

    g_sdlEnumerationStart =
        std::max(0, firstIndex);

    // Apply a changed format immediately when the section already exists.
    RefreshControllers();
}


// ------------------------------------------------------------

void GamerSection_Resize(
    int x,
    int y,
    int width,
    int height)
{
    ResizeInternal(
        x,
        y,
        width,
        height);
}


// ------------------------------------------------------------

void GamerSection_Destroy()
{
    if (g_window)
    {
        KillTimer(
            g_window,
            TIMER_REFRESH);

        DestroyWindow(
            g_window);

        g_window = nullptr;
        g_list = nullptr;
    }

    if (g_sdlInitialized)
    {
        SDL_Quit();

        g_sdlInitialized = false;
    }

    g_parent = nullptr;
    g_locationAssignments.clear();
    g_playerIndexAttempts.clear();
}
