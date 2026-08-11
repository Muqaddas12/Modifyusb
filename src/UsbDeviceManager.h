#pragma once

#include <string>
#include <vector>

struct UsbDevice
{
    // Device information
    std::string name;
    std::string vidPid;

    // USB topology
    std::string hub;
    std::string port;

    // Windows device identity
    std::string instanceId;

    // Device state
    bool enabled = false;
    bool canToggle = false;

    std::string status;
};


class UsbDeviceManager
{
public:

    // Scan connected USB devices
    void Refresh();

    // Get scanned devices
    const std::vector<UsbDevice>& GetDevices() const;

    // Enable / disable a device
    bool SetEnabled(
        const UsbDevice& device,
        bool enabled,
        std::string& error
    ) const;

    // Check whether application is running
    // with Administrator privileges
    bool IsRunningElevated() const;


private:

    // Detect USB infrastructure devices
    // such as root hubs and host controllers.
    static bool IsProtectedInfrastructure(
        const std::wstring& name,
        const std::wstring& instanceId
    );


private:

    std::vector<UsbDevice> m_devices;
};