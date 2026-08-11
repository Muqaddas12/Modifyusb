# USB Port Toggle

A lightweight Windows utility for monitoring and controlling connected removable USB devices.

USB Port Toggle detects connected USB peripherals and displays useful device information such as **device name, VID/PID, hub, port, and current state**. Users can enable or disable supported USB devices directly from the application.

## Features

* 🔌 Detect connected removable USB devices
* 🆔 Display USB **Vendor ID (VID)** and **Product ID (PID)**
* 🔗 Display USB **Hub** information
* 📍 Display USB **Port** information
* ✅ Show current device state
* 🔘 Enable or disable supported USB devices
* 🔄 Automatically refresh when USB devices are connected or removed
* 🔄 Manual **Refresh** button
* 🛡️ Uses Windows Device Installation and Configuration APIs
* 🚫 Filters out USB host controllers, root hubs, and other internal USB infrastructure
* 🪟 Native Windows GUI
* ⚡ Lightweight and fast
* 🧩 No external runtime or framework required

## Example

The application provides a simple device-management interface:

```text
┌───────────────────────────────────────────────────────────────┐
│ USB Device Control                              [ Refresh ]   │
├────────────────────┬───────────┬────────┬────────┬────────────┤
│ Device             │ VID:PID   │ Hub    │ Port   │ State      │
├────────────────────┼───────────┼────────┼────────┼────────────┤
│ PS3 Controller     │ 054C:0268 │ Hub 1  │ Port 1 │ ☑ Enabled  │
│ PS3 Controller     │ 054C:0268 │ Hub 1  │ Port 2 │ ☑ Enabled  │
│ USB Keyboard       │ 046D:C31C │ Hub 1  │ Port 3 │ ☑ Enabled  │
└────────────────────┴───────────┴────────┴────────┴────────────┘
```

## How It Works

The application uses the Windows **SetupAPI** and **Configuration Manager API** to enumerate and control devices.

The basic workflow is:

```text
Windows Device Manager
        │
        ▼
SetupAPI Device Enumeration
        │
        ▼
Filter USB Devices
        │
        ▼
Identify Removable Devices
        │
        ├── Device Name
        ├── VID / PID
        ├── Hub
        ├── Port
        └── Device State
        │
        ▼
Display in ListView
        │
        ▼
Enable / Disable Device
```

When the user changes a device checkbox, the application attempts to change the device state using the Windows Configuration Manager API.

If that method fails, it falls back to the standard Windows Device Manager property-change mechanism.

## Requirements

### Operating System

* Windows 10
* Windows 11

### Compiler

The project is currently developed and tested with:

* MinGW-w64
* GCC 16.x
* CMake
* MinGW Make

Example compiler:

```text
x86_64-w64-mingw32
GCC 16.1.0
```

## Dependencies

The project uses Windows system APIs and does not require third-party libraries.

Main Windows APIs used include:

* SetupAPI
* Configuration Manager API
* Windows Device Installation API
* Common Controls
* Windows GUI API

Libraries used during linking include:

```text
setupapi
cfgmgr32
comctl32
```

## Project Structure

```text
Modifyusb/
│
├── CMakeLists.txt
│
├── src/
│   ├── main.cpp
│   ├── UsbDeviceManager.cpp
│   └── UsbDeviceManager.h
│
└── build/
```

### `main.cpp`

Responsible for:

* Creating the Windows application window
* Creating the ListView
* Displaying USB devices
* Handling checkboxes
* Handling refresh operations
* Detecting USB connection/disconnection events

### `UsbDeviceManager.cpp`

Responsible for:

* Enumerating Windows devices
* Filtering removable USB devices
* Reading device information
* Obtaining VID/PID information
* Reading device state
* Enabling/disabling devices
* Communicating with Windows Device Manager APIs

### `UsbDeviceManager.h`

Contains:

* `UsbDevice` structure
* `UsbDeviceManager` class
* Device-management declarations

## Building From Source

Clone the repository:

```powershell
git clone https://github.com/YOUR_USERNAME/UsbPortToggle.git
```

Enter the project directory:

```powershell
cd UsbPortToggle
```

Create a build directory:

```powershell
mkdir build
cd build
```

Configure CMake:

```powershell
cmake -G "MinGW Makefiles" ..
```

Build:

```powershell
mingw32-make -j4
```

The executable will be generated as:

```text
build/UsbPortToggle.exe
```

## Running

Run the application:

```powershell
.\UsbPortToggle.exe
```

For device enable/disable operations, **Administrator privileges may be required**.

If Windows prevents the application from changing a device state, restart the application using:

```text
Right Click
    ↓
Run as administrator
```

## Device Filtering

Windows exposes many USB-related devices that are not actual user peripherals.

For example:

```text
USB Host Controller
USB Root Hub
Generic USB Hub
USB xHCI Controller
PCI USB Controller
```

These devices are infrastructure components and are not intended to appear in the application's peripheral list.

USB Port Toggle therefore filters device entries and focuses on **present removable USB devices**.

## Enable / Disable

When a device is checked:

```text
☑ Enabled
```

the application attempts to keep the device enabled.

When unchecked:

```text
☐ Disabled
```

the application requests Windows to disable the corresponding device.

The application first uses the Windows Configuration Manager API:

```cpp
CM_Enable_DevNode()
CM_Disable_DevNode()
```

If the operation fails, it attempts to use the standard SetupAPI property-change mechanism:

```cpp
DIF_PROPERTYCHANGE
```

This provides compatibility with devices whose drivers do not respond to the first method.

## Automatic Device Detection

The application listens for Windows device-change notifications:

```cpp
WM_DEVICECHANGE
```

When a USB device is connected or disconnected, the application waits briefly for Windows to finish updating the device tree and then automatically refreshes the device list.

This means the user does not normally need to restart the application after connecting a USB device.

## Limitations

Some devices cannot be disabled through software.

Windows may report a device as:

```text
CR_NOT_DISABLEABLE
```

In this situation, the application will not attempt to force the operation.

Additionally, device drivers can impose their own restrictions on enabling or disabling hardware.

Physical USB port information can also vary depending on the motherboard, USB hub, driver, and Windows device topology.

## Security & Permissions

USB device management is a privileged Windows operation.

The application does **not** bypass Windows security mechanisms.

It uses the documented Windows device-management APIs and respects the permissions provided by the operating system.

Administrator privileges may therefore be required for certain operations.

## Technology Stack

| Technology                | Purpose                           |
| ------------------------- | --------------------------------- |
| C++                       | Core application                  |
| Win32 API                 | Native Windows GUI                |
| SetupAPI                  | Device enumeration and management |
| Configuration Manager API | Device state management           |
| Common Controls           | ListView interface                |
| CMake                     | Build configuration               |
| MinGW-w64                 | Compiler/toolchain                |

## Future Improvements

Planned improvements may include:

* [ ] Accurate physical USB topology detection
* [ ] USB Hub → Port mapping
* [ ] Device serial number display
* [ ] USB connection history
* [ ] Device search/filter
* [ ] Device grouping by USB hub
* [ ] Persistent device profiles
* [ ] Remember device state
* [ ] Device context menu
* [ ] Copy device information
* [ ] Export device information
* [ ] Dark mode
* [ ] Improved modern UI
* [ ] Tray application mode
* [ ] Keyboard/controller-specific device identification

## Use Cases

USB Port Toggle can be useful for:

* USB controller management
* Testing USB peripherals
* Troubleshooting USB devices
* Temporarily disabling USB devices
* Managing multiple identical USB controllers
* USB hardware development and testing
* Emulator setups with multiple controllers
* Identifying connected USB peripherals

## Contributing

Contributions are welcome.

To contribute:

1. Fork the repository.
2. Create a new branch.

```bash
git checkout -b feature/my-feature
```

3. Make your changes.
4. Build and test the application.
5. Commit your changes.

```bash
git commit -m "Add my feature"
```

6. Push the branch.

```bash
git push origin feature/my-feature
```

7. Open a Pull Request.

## License

This project is open source.

Choose and add a license appropriate for your intended use. For example, you may use the MIT License.

## Disclaimer

This software interacts directly with Windows device management functionality.

Disabling the wrong device can affect system functionality or temporarily disconnect hardware. Use the application carefully, especially when running with Administrator privileges.

---

**USB Port Toggle**
A lightweight native Windows utility for discovering and controlling removable USB devices.
