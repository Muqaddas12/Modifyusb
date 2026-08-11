#include <windows.h>
#include <commctrl.h>

#include "UsbDeviceManager.h"
#include "GamerSection.h"

#include <string>
#include <algorithm>

namespace
{
    constexpr int IdDeviceList = 1001;
    constexpr int IdRefresh = 1002;

    constexpr int IdUsbSection = 1003;
    constexpr int IdGamerSection = 1004;

    // Gamer SDL labels can be customized here. For example, use "Pad-"
    // and 1 to display Pad-1, Pad-2, ... instead of SDL-0, SDL-1, ... .
    constexpr char GamerSdlEnumerationPrefix[] = "SDL-";
    constexpr int GamerSdlEnumerationStart = 0;

    UsbDeviceManager g_devices;

    HWND g_list = nullptr;

    HWND g_usbPanel = nullptr;
    HWND g_gamerPanel = nullptr;

    HWND g_usbButton = nullptr;
    HWND g_gamerButton = nullptr;

    bool g_refreshing = false;

    // ============================================================
    // UTF-8 -> UTF-16
    // ============================================================

    std::wstring ToWide(
        const std::string& value)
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

        if (!result.empty() &&
            result.back() == L'\0')
        {
            result.pop_back();
        }

        return result;
    }

    // ============================================================
    // USB refresh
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
                static_cast<LPARAM>(
                    index);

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

        g_refreshing = false;
    }

    // ============================================================
    // Show USB
    // ============================================================

    void ShowUSBSection()
    {
        ShowWindow(
            g_usbPanel,
            SW_SHOW);

        ShowWindow(
            g_gamerPanel,
            SW_HIDE);

        RefreshList();
    }

    // ============================================================
    // Show Gamer
    // ============================================================

    void ShowGamerSection()
    {
        ShowWindow(
            g_usbPanel,
            SW_HIDE);

        ShowWindow(
            g_gamerPanel,
            SW_SHOW);

        GamerSection_Show(true);
    }

    // ============================================================
    // Resize
    // ============================================================

    void ResizeControls(
        HWND window)
    {
        RECT rect{};

        GetClientRect(
            window,
            &rect);

        const int width =
            rect.right - rect.left;

        const int height =
            rect.bottom - rect.top;

        constexpr int buttonWidth = 150;
        constexpr int buttonHeight = 32;

        MoveWindow(
            g_usbButton,
            14,
            10,
            buttonWidth,
            buttonHeight,
            TRUE);

        MoveWindow(
            g_gamerButton,
            174,
            10,
            buttonWidth,
            buttonHeight,
            TRUE);

        constexpr int contentTop = 52;

        MoveWindow(
            g_usbPanel,
            0,
            contentTop,
            width,
            std::max(
                100,
                height - contentTop),
            TRUE);

        GamerSection_Resize(
            0,
            contentTop,
            width,
            std::max(
                100,
                height - contentTop));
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
        case WM_CREATE:
        {
            // ----------------------------------------------------
            // USB button
            // ----------------------------------------------------

            g_usbButton =
                CreateWindowW(
                    L"BUTTON",
                    L"USB Device Control",
                    WS_CHILD |
                    WS_VISIBLE |
                    BS_PUSHBUTTON,
                    14,
                    10,
                    150,
                    32,
                    window,
                    reinterpret_cast<HMENU>(
                        IdUsbSection),
                    nullptr,
                    nullptr);

            // ----------------------------------------------------
            // Gamer button
            // ----------------------------------------------------

            g_gamerButton =
                CreateWindowW(
                    L"BUTTON",
                    L"Gamer Section",
                    WS_CHILD |
                    WS_VISIBLE |
                    BS_PUSHBUTTON,
                    174,
                    10,
                    150,
                    32,
                    window,
                    reinterpret_cast<HMENU>(
                        IdGamerSection),
                    nullptr,
                    nullptr);

            // ----------------------------------------------------
            // USB panel
            // ----------------------------------------------------

            g_usbPanel =
                CreateWindowW(
                    L"STATIC",
                    L"",
                    WS_CHILD |
                    WS_VISIBLE |
                    WS_CLIPCHILDREN |
                    WS_CLIPSIBLINGS,
                    0,
                    52,
                    880,
                    500,
                    window,
                    nullptr,
                    nullptr,
                    nullptr);

            // ----------------------------------------------------
            // USB title
            // ----------------------------------------------------

            CreateWindowW(
                L"STATIC",
                L"USB Device Control",
                WS_CHILD |
                WS_VISIBLE,
                14,
                10,
                300,
                24,
                g_usbPanel,
                nullptr,
                nullptr,
                nullptr);

            CreateWindowW(
                L"STATIC",
                L"Connected removable USB devices.",
                WS_CHILD |
                WS_VISIBLE,
                14,
                34,
                400,
                20,
                g_usbPanel,
                nullptr,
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
                20,
                100,
                28,
                g_usbPanel,
                reinterpret_cast<HMENU>(
                    IdRefresh),
                nullptr,
                nullptr);

            // ----------------------------------------------------
            // USB list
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
                    68,
                    800,
                    400,
                    g_usbPanel,
                    reinterpret_cast<HMENU>(
                        IdDeviceList),
                    nullptr,
                    nullptr);

            ListView_SetExtendedListViewStyle(
                g_list,
                LVS_EX_FULLROWSELECT |
                LVS_EX_GRIDLINES |
                LVS_EX_CHECKBOXES);

            // ----------------------------------------------------
            // USB columns
            // ----------------------------------------------------

            LVCOLUMNW column{};

            column.mask =
                LVCF_TEXT |
                LVCF_WIDTH;

            column.pszText =
                const_cast<wchar_t*>(
                    L"Device");

            column.cx = 320;

            ListView_InsertColumn(
                g_list,
                0,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"VID:PID");

            column.cx = 110;

            ListView_InsertColumn(
                g_list,
                1,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"Hub");

            column.cx = 100;

            ListView_InsertColumn(
                g_list,
                2,
                &column);

            column.pszText =
                const_cast<wchar_t*>(
                    L"Port");

            column.cx = 100;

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

            // ----------------------------------------------------
            // Gamer section
            // ----------------------------------------------------

            g_gamerPanel = nullptr;

            GamerSection_SetSdlEnumeration(
                GamerSdlEnumerationPrefix,
                GamerSdlEnumerationStart);

            GamerSection_Create(
                window);

            // Gamer starts hidden
            GamerSection_Show(false);

            // ----------------------------------------------------
            // Initial USB refresh
            // ----------------------------------------------------

            RefreshList();

            return 0;
        }

        case WM_SIZE:
        {
            ResizeControls(
                window);

            return 0;
        }

        case WM_COMMAND:
        {
            const int id =
                LOWORD(wParam);

            if (id == IdRefresh)
            {
                RefreshList();
                return 0;
            }

            if (id == IdUsbSection)
            {
                ShowUSBSection();
                return 0;
            }

            if (id == IdGamerSection)
            {
                ShowGamerSection();
                return 0;
            }

            break;
        }

        case WM_DEVICECHANGE:
        {
            SetTimer(
                window,
                1,
                600,
                nullptr);

            // Keep the SDL controller list in sync with hot-plug changes as
            // well as the USB device list. The refresh pumps SDL events.
            GamerSection_Refresh();

            return 0;
        }

        case WM_TIMER:
        {
            if (wParam == 1)
            {
                KillTimer(
                    window,
                    1);

                RefreshList();
                GamerSection_Refresh();
            }

            return 0;
        }

        case WM_NOTIFY:
        {
            const auto* notification =
                reinterpret_cast<
                    const NMHDR*>(
                        lParam);

            if (notification->idFrom !=
                    IdDeviceList ||
                notification->code !=
                    LVN_ITEMCHANGED ||
                g_refreshing)
            {
                break;
            }

            const auto* change =
                reinterpret_cast<
                    const NMLISTVIEW*>(
                        lParam);

            if ((change->uChanged &
                 LVIF_STATE) == 0 ||
                change->iItem < 0)
            {
                break;
            }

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

        case WM_DESTROY:
        {
            KillTimer(
                window,
                1);

            GamerSection_Destroy();

            PostQuitMessage(0);

            return 0;
        }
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
    // --------------------------------------------------------
    // Common controls
    // --------------------------------------------------------

    INITCOMMONCONTROLSEX controls{
        sizeof(controls),
        ICC_LISTVIEW_CLASSES
    };

    InitCommonControlsEx(
        &controls);

    // --------------------------------------------------------
    // Register main window
    // --------------------------------------------------------

    WNDCLASSW windowClass{};

    windowClass.hInstance =
        instance;

    windowClass.lpszClassName =
        L"UsbPortToggleWindow";

    windowClass.lpfnWndProc =
        WindowProc;

    windowClass.hCursor =
        LoadCursorW(
            nullptr,
            IDC_ARROW);

    windowClass.hbrBackground =
        reinterpret_cast<HBRUSH>(
            COLOR_WINDOW + 1);

    if (!RegisterClassW(
            &windowClass))
    {
        return 1;
    }

    // --------------------------------------------------------
    // Create main window
    // --------------------------------------------------------

    HWND window =
        CreateWindowExW(
            0,
            windowClass.lpszClassName,
            L"USB Port Toggle",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            1000,
            650,
            nullptr,
            nullptr,
            instance,
            nullptr);

    if (!window)
        return 1;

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

    return 0;
}
