#include <windows.h>
#include <commctrl.h>

#include "UsbDeviceManager.h"
#include "GamerSection.h"

#include <string>


namespace
{

constexpr int IdDeviceList = 1001;
constexpr int IdRefresh = 1002;
constexpr int IdStatus = 1003;

constexpr int IdUsbSection = 1004;
constexpr int IdGamerSection = 1005;

UsbDeviceManager g_devices;

HWND g_list = nullptr;
HWND g_status = nullptr;

HWND g_usbButton = nullptr;
HWND g_gamerButton = nullptr;

bool g_refreshing = false;


// ============================================================
// UTF-8 -> UTF-16
// ============================================================

std::wstring ToWide(const std::string& value)
{
    if (value.empty())
        return {};

    const int size =
        MultiByteToWideChar(
            CP_UTF8,
            0,
            value.c_str(),
            -1,
            nullptr,
            0);

    if (size <= 0)
        return {};

    std::wstring result(
        size,
        L'\0');

    MultiByteToWideChar(
        CP_UTF8,
        0,
        value.c_str(),
        -1,
        result.data(),
        size);

    result.pop_back();

    return result;
}


// ============================================================
// Show USB Section
// ============================================================

void ShowUsbSection()
{
    // USB controls
    if (g_list)
        ShowWindow(g_list, SW_SHOW);

    if (g_status)
        ShowWindow(g_status, SW_SHOW);

    if (g_usbButton)
        EnableWindow(g_usbButton, FALSE);

    if (g_gamerButton)
        EnableWindow(g_gamerButton, TRUE);

    HWND refreshButton =
        GetDlgItem(
            GetParent(g_list),
            IdRefresh);

    if (refreshButton)
        ShowWindow(refreshButton, SW_SHOW);

    // Gamer section
    GamerSection_Hide();
}


// ============================================================
// Show Gamer Section
// ============================================================

void ShowGamerSection(HWND window)
{
    // USB controls
    if (g_list)
        ShowWindow(g_list, SW_HIDE);

    if (g_status)
        ShowWindow(g_status, SW_HIDE);

    HWND refreshButton =
        GetDlgItem(
            window,
            IdRefresh);

    if (refreshButton)
        ShowWindow(refreshButton, SW_HIDE);

    // Buttons
    if (g_usbButton)
        EnableWindow(g_usbButton, TRUE);

    if (g_gamerButton)
        EnableWindow(g_gamerButton, FALSE);

    // Gamer section
    GamerSection_Show();

    RECT rect{};

    GetClientRect(
        window,
        &rect);

    GamerSection_Resize(
        rect.right - rect.left,
        rect.bottom - rect.top);
}


// ============================================================
// Update status
// ============================================================

void UpdateStatusText()
{
    if (!g_status)
        return;

    const auto& devices =
        g_devices.GetDevices();

    std::wstring text =
        L"Connected removable USB devices: " +
        std::to_wstring(devices.size());

    SetWindowTextW(
        g_status,
        text.c_str());
}


// ============================================================
// Refresh USB list
// ============================================================

void RefreshList()
{
    if (!g_list)
        return;

    g_refreshing = true;

    g_devices.Refresh();

    ListView_DeleteAllItems(
        g_list);


    const auto& devices =
        g_devices.GetDevices();


    for (size_t index = 0;
         index < devices.size();
         ++index)
    {
        const UsbDevice& device =
            devices[index];


        const std::wstring name =
            ToWide(device.name);

        const std::wstring vidPid =
            ToWide(device.vidPid);

        const std::wstring hub =
            ToWide(device.hub);

        const std::wstring port =
            ToWide(device.port);

        const std::wstring status =
            ToWide(device.status);


        LVITEMW item{};

        item.mask =
            LVIF_TEXT |
            LVIF_PARAM;

        item.iItem =
            static_cast<int>(index);

        item.pszText =
            const_cast<wchar_t*>(
                name.c_str());

        item.lParam =
            static_cast<LPARAM>(index);


        const int row =
            ListView_InsertItem(
                g_list,
                &item);


        if (row < 0)
            continue;


        ListView_SetItemText(
            g_list,
            row,
            1,
            const_cast<wchar_t*>(
                vidPid.c_str()));


        ListView_SetItemText(
            g_list,
            row,
            2,
            const_cast<wchar_t*>(
                hub.c_str()));


        ListView_SetItemText(
            g_list,
            row,
            3,
            const_cast<wchar_t*>(
                port.c_str()));


        ListView_SetItemText(
            g_list,
            row,
            4,
            const_cast<wchar_t*>(
                status.c_str()));


        ListView_SetCheckState(
            g_list,
            row,
            device.enabled);
    }


    UpdateStatusText();

    g_refreshing = false;
}


// ============================================================
// Resize controls
// ============================================================

void ResizeControls(HWND window)
{
    RECT rect{};

    GetClientRect(
        window,
        &rect);

    const int width =
        rect.right - rect.left;

    const int height =
        rect.bottom - rect.top;


    // --------------------------------------------------------
    // Navigation buttons
    // --------------------------------------------------------

    if (g_usbButton)
    {
        MoveWindow(
            g_usbButton,
            14,
            40,
            150,
            30,
            TRUE);
    }


    if (g_gamerButton)
    {
        MoveWindow(
            g_gamerButton,
            170,
            40,
            150,
            30,
            TRUE);
    }


    // --------------------------------------------------------
    // Refresh
    // --------------------------------------------------------

    HWND refreshButton =
        GetDlgItem(
            window,
            IdRefresh);

    if (refreshButton)
    {
        MoveWindow(
            refreshButton,
            width - 120,
            40,
            100,
            30,
            TRUE);
    }


    // --------------------------------------------------------
    // USB List
    // --------------------------------------------------------

    if (g_list)
    {
        MoveWindow(
            g_list,
            14,
            80,
            width - 28,
            height - 120,
            TRUE);
    }


    // --------------------------------------------------------
    // Status
    // --------------------------------------------------------

    if (g_status)
    {
        MoveWindow(
            g_status,
            14,
            height - 32,
            width - 28,
            22,
            TRUE);
    }


    // --------------------------------------------------------
    // Gamer section
    // --------------------------------------------------------

    GamerSection_Resize(
        width,
        height);
}


// ============================================================
// Window procedure
// ============================================================

LRESULT CALLBACK WindowProc(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {

    // ========================================================
    // CREATE
    // ========================================================

    case WM_CREATE:
    {
        // ----------------------------------------------------
        // Title
        // ----------------------------------------------------

        CreateWindowW(
            L"STATIC",
            L"USB Device Control",
            WS_CHILD |
            WS_VISIBLE,
            14,
            10,
            300,
            26,
            window,
            nullptr,
            nullptr,
            nullptr);


        // ----------------------------------------------------
        // USB Section button
        // ----------------------------------------------------

        g_usbButton =
            CreateWindowW(
                L"BUTTON",
                L"USB Device Control",
                WS_CHILD |
                WS_VISIBLE |
                BS_PUSHBUTTON,
                14,
                40,
                150,
                30,
                window,
                reinterpret_cast<HMENU>(
                    IdUsbSection),
                nullptr,
                nullptr);


        // ----------------------------------------------------
        // Gamer Section button
        // ----------------------------------------------------

        g_gamerButton =
            CreateWindowW(
                L"BUTTON",
                L"Gamer Section",
                WS_CHILD |
                WS_VISIBLE |
                BS_PUSHBUTTON,
                170,
                40,
                150,
                30,
                window,
                reinterpret_cast<HMENU>(
                    IdGamerSection),
                nullptr,
                nullptr);


        // ----------------------------------------------------
        // Refresh button
        // ----------------------------------------------------

        CreateWindowW(
            L"BUTTON",
            L"Refresh",
            WS_CHILD |
            WS_VISIBLE |
            BS_PUSHBUTTON,
            760,
            40,
            100,
            30,
            window,
            reinterpret_cast<HMENU>(
                IdRefresh),
            nullptr,
            nullptr);


        // ----------------------------------------------------
        // USB ListView
        // ----------------------------------------------------

        g_list =
            CreateWindowExW(
                WS_EX_CLIENTEDGE,
                WC_LISTVIEWW,
                L"",
                WS_CHILD |
                WS_VISIBLE |
                LVS_REPORT |
                LVS_SINGLESEL,
                14,
                80,
                850,
                400,
                window,
                reinterpret_cast<HMENU>(
                    IdDeviceList),
                nullptr,
                nullptr);


        if (!g_list)
        {
            MessageBoxW(
                window,
                L"Could not create USB device list.",
                L"USB Port Toggle",
                MB_ICONERROR |
                MB_OK);

            return -1;
        }


        ListView_SetExtendedListViewStyle(
            g_list,
            LVS_EX_FULLROWSELECT |
            LVS_EX_GRIDLINES |
            LVS_EX_CHECKBOXES);


        // ----------------------------------------------------
        // Columns
        // ----------------------------------------------------

        LVCOLUMNW column{};

        column.mask =
            LVCF_TEXT |
            LVCF_WIDTH;


        column.pszText =
            const_cast<wchar_t*>(
                L"Device");

        column.cx =
            340;

        ListView_InsertColumn(
            g_list,
            0,
            &column);


        column.pszText =
            const_cast<wchar_t*>(
                L"VID:PID");

        column.cx =
            110;

        ListView_InsertColumn(
            g_list,
            1,
            &column);


        column.pszText =
            const_cast<wchar_t*>(
                L"Hub");

        column.cx =
            110;

        ListView_InsertColumn(
            g_list,
            2,
            &column);


        column.pszText =
            const_cast<wchar_t*>(
                L"Port");

        column.cx =
            110;

        ListView_InsertColumn(
            g_list,
            3,
            &column);


        column.pszText =
            const_cast<wchar_t*>(
                L"State");

        column.cx =
            130;

        ListView_InsertColumn(
            g_list,
            4,
            &column);


        // ----------------------------------------------------
        // Status
        // ----------------------------------------------------

        g_status =
            CreateWindowW(
                L"STATIC",
                L"",
                WS_CHILD |
                WS_VISIBLE,
                14,
                500,
                800,
                22,
                window,
                reinterpret_cast<HMENU>(
                    IdStatus),
                nullptr,
                nullptr);


        // ----------------------------------------------------
        // Create Gamer Section
        // ----------------------------------------------------

        if (!GamerSection_Create(window))
        {
            MessageBoxW(
                window,
                L"Could not create Gamer Section.",
                L"USB Port Toggle",
                MB_ICONERROR |
                MB_OK);
        }


        // Gamer section is hidden initially.
        GamerSection_Hide();


        // USB is the initial section.
        if (g_usbButton)
            EnableWindow(
                g_usbButton,
                FALSE);

        if (g_gamerButton)
            EnableWindow(
                g_gamerButton,
                TRUE);


        // Initial USB scan
        RefreshList();

        return 0;
    }


    // ========================================================
    // RESIZE
    // ========================================================

    case WM_SIZE:

        ResizeControls(window);

        return 0;


    // ========================================================
    // BUTTONS
    // ========================================================

    case WM_COMMAND:
    {
        const int command =
            LOWORD(wParam);


        // ----------------------------------------------------
        // USB Device Control
        // ----------------------------------------------------

        if (command ==
            IdUsbSection)
        {
            GamerSection_Hide();

            if (g_list)
                ShowWindow(
                    g_list,
                    SW_SHOW);

            if (g_status)
                ShowWindow(
                    g_status,
                    SW_SHOW);


            HWND refreshButton =
                GetDlgItem(
                    window,
                    IdRefresh);

            if (refreshButton)
                ShowWindow(
                    refreshButton,
                    SW_SHOW);


            if (g_usbButton)
                EnableWindow(
                    g_usbButton,
                    FALSE);

            if (g_gamerButton)
                EnableWindow(
                    g_gamerButton,
                    TRUE);

            return 0;
        }


        // ----------------------------------------------------
        // Gamer Section
        // ----------------------------------------------------

        if (command ==
            IdGamerSection)
        {
            ShowGamerSection(window);

            return 0;
        }


        // ----------------------------------------------------
        // Refresh
        // ----------------------------------------------------

        if (command ==
            IdRefresh)
        {
            RefreshList();

            return 0;
        }

        return 0;
    }


    // ========================================================
    // USB DEVICE CHANGE
    // ========================================================

    case WM_DEVICECHANGE:

        SetTimer(
            window,
            1,
            600,
            nullptr);

        return 0;


    // ========================================================
    // TIMER
    // ========================================================

    case WM_TIMER:

        if (wParam == 1)
        {
            KillTimer(
                window,
                1);

            RefreshList();
        }

        return 0;


    // ========================================================
    // LISTVIEW
    // ========================================================

    case WM_NOTIFY:
    {
        const NMHDR* notification =
            reinterpret_cast<const NMHDR*>(
                lParam);


        if (!notification)
            break;


        if (notification->idFrom !=
            IdDeviceList)
        {
            break;
        }


        if (notification->code !=
            LVN_ITEMCHANGED)
        {
            break;
        }


        if (g_refreshing)
            break;


        const NMLISTVIEW* change =
            reinterpret_cast<const NMLISTVIEW*>(
                lParam);


        if ((change->uChanged &
             LVIF_STATE) == 0)
        {
            break;
        }


        const UINT oldState =
            (change->uOldState &
             LVIS_STATEIMAGEMASK) >> 12;

        const UINT newState =
            (change->uNewState &
             LVIS_STATEIMAGEMASK) >> 12;


        if (oldState == newState)
            break;


        if (change->iItem < 0)
            break;


        const int index =
            static_cast<int>(
                change->lParam);


        const auto& devices =
            g_devices.GetDevices();


        if (index < 0 ||
            index >=
                static_cast<int>(
                    devices.size()))
        {
            break;
        }


        const bool requestedEnabled =
            ListView_GetCheckState(
                g_list,
                change->iItem) != FALSE;


        if (requestedEnabled ==
            devices[index].enabled)
        {
            break;
        }


        std::string error;


        if (!g_devices.SetEnabled(
                devices[index],
                requestedEnabled,
                error))
        {
            MessageBoxW(
                window,
                ToWide(error).c_str(),
                L"USB Device Control",
                MB_ICONWARNING |
                MB_OK);
        }


        RefreshList();

        return 0;
    }


    // ========================================================
    // DESTROY
    // ========================================================

    case WM_DESTROY:

        PostQuitMessage(0);

        return 0;
    }


    return DefWindowProcW(
        window,
        message,
        wParam,
        lParam);
}

} // namespace


// ============================================================
// WinMain
// ============================================================

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int showCommand)
{
    INITCOMMONCONTROLSEX controls{};

    controls.dwSize =
        sizeof(controls);

    controls.dwICC =
        ICC_LISTVIEW_CLASSES;


    InitCommonControlsEx(
        &controls);


    // --------------------------------------------------------
    // Window class
    // --------------------------------------------------------

    WNDCLASSW windowClass{};

    windowClass.hInstance =
        instance;

    windowClass.lpszClassName =
        L"UsbPortToggleWindow";

    windowClass.lpfnWndProc =
        WindowProc;

    windowClass.hCursor =
        LoadCursor(
            nullptr,
            IDC_ARROW);

    windowClass.hbrBackground =
        reinterpret_cast<HBRUSH>(
            COLOR_WINDOW + 1);


    RegisterClassW(
        &windowClass);


    // --------------------------------------------------------
    // Main window
    // --------------------------------------------------------

    HWND window =
        CreateWindowExW(
            0,
            windowClass.lpszClassName,
            L"USB Port Toggle",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            950,
            600,
            nullptr,
            nullptr,
            instance,
            nullptr);


    if (!window)
    {
        MessageBoxW(
            nullptr,
            L"Could not create application window.",
            L"USB Port Toggle",
            MB_ICONERROR |
            MB_OK);

        return 1;
    }


    ShowWindow(
        window,
        showCommand);

    UpdateWindow(
        window);


    // --------------------------------------------------------
    // Message loop
    // --------------------------------------------------------

    MSG message{};

    while (
        GetMessageW(
            &message,
            nullptr,
            0,
            0) > 0)
    {
        TranslateMessage(
            &message);

        DispatchMessageW(
            &message);
    }


    return static_cast<int>(
        message.wParam);
}