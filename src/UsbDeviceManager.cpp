#include "UsbDeviceManager.h"

#include <windows.h>
#include <cfgmgr32.h>
#include <setupapi.h>
#include <devpkey.h>

#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>


#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")


namespace
{

// ------------------------------------------------------------
// USB device bus-reported description
// ------------------------------------------------------------

const DEVPROPKEY BusReportedDeviceDescription =
{
    { 0x540b947e, 0x8b40, 0x45bc,
      { 0xa8, 0xa2, 0x6a, 0x0b, 0x89, 0x4c, 0xbd, 0xa2 } },
    4
};


// ------------------------------------------------------------
// UTF-16 -> UTF-8
// ------------------------------------------------------------

std::string ToUtf8(const std::wstring& value)
{
    if (value.empty())
        return {};

    const int size =
        WideCharToMultiByte(
            CP_UTF8,
            0,
            value.c_str(),
            -1,
            nullptr,
            0,
            nullptr,
            nullptr);

    if (size <= 0)
        return {};

    std::string result(size, '\0');

    WideCharToMultiByte(
        CP_UTF8,
        0,
        value.c_str(),
        -1,
        result.data(),
        size,
        nullptr,
        nullptr);

    result.pop_back();

    return result;
}


// ------------------------------------------------------------
// UTF-8 -> UTF-16
// ------------------------------------------------------------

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

    std::wstring result(size, L'\0');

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


// ------------------------------------------------------------
// Registry device property
// ------------------------------------------------------------

std::wstring GetStringProperty(
    HDEVINFO set,
    SP_DEVINFO_DATA& data,
    DWORD property)
{
    DWORD bytes = 0;

    SetupDiGetDeviceRegistryPropertyW(
        set,
        &data,
        property,
        nullptr,
        nullptr,
        0,
        &bytes);

    if (bytes == 0)
        return {};

    std::vector<wchar_t> buffer(
        (bytes / sizeof(wchar_t)) + 1);

    if (!SetupDiGetDeviceRegistryPropertyW(
            set,
            &data,
            property,
            nullptr,
            reinterpret_cast<PBYTE>(buffer.data()),
            bytes,
            nullptr))
    {
        return {};
    }

    return buffer.data();
}


// ------------------------------------------------------------
// Device property
// ------------------------------------------------------------

std::wstring GetDevicePropertyString(
    HDEVINFO set,
    SP_DEVINFO_DATA& data,
    const DEVPROPKEY& property)
{
    DEVPROPTYPE type = 0;
    DWORD bytes = 0;

    SetupDiGetDevicePropertyW(
        set,
        &data,
        &property,
        &type,
        nullptr,
        0,
        &bytes,
        0);

    if (bytes == 0)
        return {};

    std::vector<wchar_t> buffer(
        (bytes / sizeof(wchar_t)) + 1);

    if (!SetupDiGetDevicePropertyW(
            set,
            &data,
            &property,
            &type,
            reinterpret_cast<PBYTE>(buffer.data()),
            bytes,
            nullptr,
            0))
    {
        return {};
    }

    return buffer.data();
}


// ------------------------------------------------------------
// Get device instance ID
// ------------------------------------------------------------

std::wstring GetInstanceId(
    HDEVINFO set,
    SP_DEVINFO_DATA& data)
{
    DWORD characters = 0;

    SetupDiGetDeviceInstanceIdW(
        set,
        &data,
        nullptr,
        0,
        &characters);

    if (characters == 0)
        return {};

    std::vector<wchar_t> buffer(characters + 1);

    if (!SetupDiGetDeviceInstanceIdW(
            set,
            &data,
            buffer.data(),
            static_cast<DWORD>(buffer.size()),
            nullptr))
    {
        return {};
    }

    return buffer.data();
}


// ------------------------------------------------------------
// Windows error message
// ------------------------------------------------------------

std::string WindowsErrorMessage(DWORD error)
{
    LPWSTR message = nullptr;

    const DWORD length =
        FormatMessageW(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            error,
            0,
            reinterpret_cast<LPWSTR>(&message),
            0,
            nullptr);

    if (length == 0)
    {
        return "Windows error " +
               std::to_string(error);
    }

    std::wstring text(
        message,
        length);

    LocalFree(message);

    while (!text.empty() &&
           (text.back() == L'\r' ||
            text.back() == L'\n'))
    {
        text.pop_back();
    }

    return ToUtf8(text);
}


// ------------------------------------------------------------
// Extract VID and PID from instance ID
//
// Example:
//
// USB\VID_054C&PID_0268\...
//
// becomes:
//
// 054C:0268
// ------------------------------------------------------------

std::string ExtractVidPid(
    const std::wstring& instanceId)
{
    std::wstring upper = instanceId;

    std::transform(
        upper.begin(),
        upper.end(),
        upper.begin(),
        [](wchar_t c)
        {
            return static_cast<wchar_t>(
                std::towupper(c));
        });

    const size_t vidPos =
        upper.find(L"VID_");

    const size_t pidPos =
        upper.find(L"PID_");

    if (vidPos == std::wstring::npos ||
        pidPos == std::wstring::npos)
    {
        return "Unknown";
    }

    if (vidPos + 8 > upper.size() ||
        pidPos + 8 > upper.size())
    {
        return "Unknown";
    }

    const std::wstring vid =
        upper.substr(
            vidPos + 4,
            4);

    const std::wstring pid =
        upper.substr(
            pidPos + 4,
            4);

    return ToUtf8(vid + L":" + pid);
}


// ------------------------------------------------------------
// Extract USB hub / port from location information
//
// Examples:
//
// "Port_#0001.Hub_#0003"
// "Port_#0002.Hub_#0001"
//
// Output:
//
// Hub 3
// Port 1
// ------------------------------------------------------------

void ExtractHubAndPort(
    const std::wstring& location,
    std::string& hub,
    std::string& port)
{
    hub = "Unknown";
    port = "Unknown";

    std::wstring upper = location;

    std::transform(
        upper.begin(),
        upper.end(),
        upper.begin(),
        [](wchar_t c)
        {
            return static_cast<wchar_t>(
                std::towupper(c));
        });


    // --------------------------------------------------------
    // PORT
    // --------------------------------------------------------

    const size_t portPos =
        upper.find(L"PORT_#");

    if (portPos != std::wstring::npos)
    {
        size_t start =
            portPos + 6;

        size_t end =
            upper.find(
                L'.',
                start);

        if (end == std::wstring::npos)
            end = upper.size();

        if (end > start)
        {
            const std::wstring number =
                upper.substr(
                    start,
                    end - start);

            port = "Port " +
                   ToUtf8(number);
        }
    }


    // --------------------------------------------------------
    // HUB
    // --------------------------------------------------------

    const size_t hubPos =
        upper.find(L"HUB_#");

    if (hubPos != std::wstring::npos)
    {
        size_t start =
            hubPos + 5;

        size_t end =
            upper.find(
                L'.',
                start);

        if (end == std::wstring::npos)
            end = upper.size();

        if (end > start)
        {
            const std::wstring number =
                upper.substr(
                    start,
                    end - start);

            hub = "Hub " +
                  ToUtf8(number);
        }
    }
}


// ------------------------------------------------------------
// Device state change using SetupAPI
// ------------------------------------------------------------

bool ChangeDeviceStateThroughSetupApi(
    const std::wstring& instanceId,
    bool enabled,
    std::string& error)
{
    HDEVINFO set =
        SetupDiCreateDeviceInfoList(
            nullptr,
            nullptr);

    if (set == INVALID_HANDLE_VALUE)
    {
        error =
            "Could not open Windows device setup: " +
            WindowsErrorMessage(GetLastError());

        return false;
    }


    SP_DEVINFO_DATA data{};

    data.cbSize =
        sizeof(data);


    if (!SetupDiOpenDeviceInfoW(
            set,
            instanceId.c_str(),
            nullptr,
            0,
            &data))
    {
        error =
            "Could not find this USB device: " +
            WindowsErrorMessage(GetLastError());

        SetupDiDestroyDeviceInfoList(set);

        return false;
    }


    SP_PROPCHANGE_PARAMS parameters{};

    parameters.ClassInstallHeader.cbSize =
        sizeof(SP_CLASSINSTALL_HEADER);

    parameters.ClassInstallHeader.InstallFunction =
        DIF_PROPERTYCHANGE;

    parameters.StateChange =
        enabled
        ? DICS_ENABLE
        : DICS_DISABLE;

    parameters.Scope =
        DICS_FLAG_GLOBAL;

    parameters.HwProfile =
        0;


    const bool configured =
        SetupDiSetClassInstallParamsW(
            set,
            &data,
            &parameters.ClassInstallHeader,
            sizeof(parameters));


    const bool changed =
        configured &&
        SetupDiCallClassInstaller(
            DIF_PROPERTYCHANGE,
            set,
            &data);


    if (!changed)
    {
        error =
            "Windows Device Manager could not change "
            "this device: " +
            WindowsErrorMessage(
                GetLastError());
    }


    SetupDiDestroyDeviceInfoList(set);

    return changed;
}

} // namespace


// ============================================================
// Refresh
// ============================================================

void UsbDeviceManager::Refresh()
{
    m_devices.clear();


    // --------------------------------------------------------
    // Enumerate USB devices
    // --------------------------------------------------------

    HDEVINFO set = SetupDiGetClassDevsW(
    nullptr,
    nullptr,
    nullptr,
    DIGCF_ALLCLASSES | DIGCF_PRESENT);


    if (set == INVALID_HANDLE_VALUE)
        return;


    for (DWORD index = 0;; ++index)
    {
        SP_DEVINFO_DATA data{};

        data.cbSize =
            sizeof(data);


        if (!SetupDiEnumDeviceInfo(
                set,
                index,
                &data))
        {
            break;
        }


        // ----------------------------------------------------
        // Instance ID
        // ----------------------------------------------------

        const std::wstring instanceId =
            GetInstanceId(
                set,
                data);

                const bool isUsbDevice =
    instanceId.rfind(L"USB\\", 0) == 0 ||
    instanceId.rfind(L"USBSTOR\\", 0) == 0;

        // ----------------------------------------------------
        // Device name
        // ----------------------------------------------------

        std::wstring name =
            GetDevicePropertyString(
                set,
                data,
                BusReportedDeviceDescription);


        if (name.empty())
        {
            name =
                GetStringProperty(
                    set,
                    data,
                    SPDRP_FRIENDLYNAME);
        }


        if (name.empty())
        {
            name =
                GetStringProperty(
                    set,
                    data,
                    SPDRP_DEVICEDESC);
        }


        // ----------------------------------------------------
        // Location
        // ----------------------------------------------------

        const std::wstring location =
            GetStringProperty(
                set,
                data,
                SPDRP_LOCATION_INFORMATION);


        // ----------------------------------------------------
        // Status
        // ----------------------------------------------------

        ULONG status = 0;
        ULONG problem = 0;

        CM_Get_DevNode_Status(
            &status,
            &problem,
            data.DevInst,
            0);


        const bool enabled =
            (status & DN_STARTED) != 0;


        const bool canToggle =
            (status & DN_DISABLEABLE) != 0;


        // ----------------------------------------------------
        // Capabilities
        // ----------------------------------------------------

        DWORD capabilities = 0;

        DWORD propertyType = 0;
        DWORD bytes = 0;


        SetupDiGetDeviceRegistryPropertyW(
            set,
            &data,
            SPDRP_CAPABILITIES,
            &propertyType,
            reinterpret_cast<PBYTE>(
                &capabilities),
            sizeof(capabilities),
            &bytes);


        const bool removable =
            (capabilities &
             CM_DEVCAP_REMOVABLE) != 0;


        // ----------------------------------------------------
        // Protected infrastructure
        // ----------------------------------------------------

        const bool protectedDevice =
            IsProtectedInfrastructure(
                name,
                instanceId);


        // ----------------------------------------------------
        // IMPORTANT
        //
        // We only want actual removable USB
        // peripherals.
        //
        // This removes:
        //
        // USB Host Controller
        // USB Root Hub
        // Generic USB Hub
        // PCI USB Controller
        // internal USB infrastructure
        // ----------------------------------------------------

     if (!isUsbDevice || protectedDevice || !removable)
    continue;

        // ----------------------------------------------------
        // VID / PID
        // ----------------------------------------------------

        const std::string vidPid =
            ExtractVidPid(
                instanceId);


        // ----------------------------------------------------
        // Hub / Port
        // ----------------------------------------------------

        std::string hub;
        std::string port;

        ExtractHubAndPort(
            location,
            hub,
            port);


        // ----------------------------------------------------
        // Build device
        // ----------------------------------------------------

        UsbDevice device;


        device.name =
            ToUtf8(
                name.empty()
                ? L"Unnamed USB device"
                : name);


        device.vidPid =
            vidPid;


        device.hub =
            hub;


        device.port =
            port;


        device.instanceId =
            ToUtf8(
                instanceId);


        device.enabled =
            enabled;


        device.canToggle =
            canToggle;


        if (!canToggle)
        {
            device.status =
                "Not Disableable";
        }
        else if (enabled)
        {
            device.status =
                "Enabled";
        }
        else
        {
            device.status =
                "Disabled";
        }


        m_devices.push_back(
            std::move(device));
    }


    SetupDiDestroyDeviceInfoList(
        set);
}


// ============================================================
// GetDevices
// ============================================================

const std::vector<UsbDevice>&
UsbDeviceManager::GetDevices() const
{
    return m_devices;
}


// ============================================================
// Enable / Disable
// ============================================================

bool UsbDeviceManager::SetEnabled(
    const UsbDevice& device,
    bool enabled,
    std::string& error) const
{
    if (!device.canToggle)
    {
        error =
            "Windows marks this USB device as "
            "non-disableable.";

        return false;
    }


    if (!IsRunningElevated())
    {
        error =
            "Run this application as Administrator.";

        return false;
    }


    const std::wstring id =
        ToWide(
            device.instanceId);


    if (id.empty())
    {
        error =
            "Invalid USB device instance ID.";

        return false;
    }


    // --------------------------------------------------------
    // Try Configuration Manager first
    // --------------------------------------------------------

    DEVINST devInst{};


    CONFIGRET locateResult =
        CM_Locate_DevNodeW(
            &devInst,
            const_cast<DEVINSTID_W>(
                id.c_str()),
            CM_LOCATE_DEVNODE_NORMAL);


    if (locateResult ==
        CR_SUCCESS)
    {
        CONFIGRET result;


        if (enabled)
        {
            result =
                CM_Enable_DevNode(
                    devInst,
                    0);
        }
        else
        {
            result =
                CM_Disable_DevNode(
                    devInst,
                    CM_DISABLE_UI_NOT_OK);
        }


        if (result == CR_SUCCESS)
            return true;
    }


    // --------------------------------------------------------
    // Fallback to SetupAPI
    // --------------------------------------------------------

    if (ChangeDeviceStateThroughSetupApi(
            id,
            enabled,
            error))
    {
        return true;
    }


    if (error.empty())
    {
        error =
            "Windows could not change the USB device state.";
    }


    if (locateResult != CR_SUCCESS)
    {
        error +=
            " Configuration Manager result: " +
            std::to_string(
                static_cast<unsigned long>(
                    locateResult));
    }


    return false;
}


// ============================================================
// Administrator check
// ============================================================

bool UsbDeviceManager::IsRunningElevated() const
{
    HANDLE token = nullptr;


    if (!OpenProcessToken(
            GetCurrentProcess(),
            TOKEN_QUERY,
            &token))
    {
        return false;
    }


    TOKEN_ELEVATION elevation{};

    DWORD bytes = 0;


    const bool elevated =
        GetTokenInformation(
            token,
            TokenElevation,
            &elevation,
            sizeof(elevation),
            &bytes) &&
        elevation.TokenIsElevated;


    CloseHandle(token);


    return elevated;
}


// ============================================================
// Protected infrastructure detection
// ============================================================

bool UsbDeviceManager::IsProtectedInfrastructure(
    const std::wstring& name,
    const std::wstring& instanceId)
{
    std::wstring value =
        name + L" " + instanceId;


    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](wchar_t c)
        {
            return static_cast<wchar_t>(
                std::towupper(c));
        });


    // --------------------------------------------------------
    // USB infrastructure
    // --------------------------------------------------------

    if (value.find(
            L"ROOT_HUB") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"USB ROOT HUB") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"GENERIC USB HUB") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"USB XHCI") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"USB HOST CONTROLLER") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"USB HOST CONTROLLER") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"PCI BUS") !=
        std::wstring::npos)
    {
        return true;
    }


    if (value.find(
            L"USB CONTROLLER") !=
        std::wstring::npos)
    {
        return true;
    }


    return false;
}