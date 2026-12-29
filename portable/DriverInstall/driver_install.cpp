// DriverInstall - installs / removes the FxSound virtual audio device (fxvad)
// without the official FxSound application, so the portable package can work
// on a clean Windows install after a single run of the .bat file.
//
//   DriverInstall.exe install <fxvad.inf> <hardware id>
//   DriverInstall.exe remove  <hardware id>
//   DriverInstall.exe status  <hardware id>
//
// "install" recreates what devcon does for a root enumerated device:
// create the device node from the INF class, tag it with the hardware id that
// the INF declares (Root\FXVAD) and hand it to the PnP installer so the driver
// package and the kernel service get registered.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <newdev.h>
#include <cfgmgr32.h>
#include <cstdio>
#include <cwctype>
#include <cstdarg>
#include <string>
#include <vector>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "newdev.lib")
#pragma comment(lib, "advapi32.lib")

static void say(const wchar_t* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vwprintf(fmt, args);
    va_end(args);
    wprintf(L"\n");
    fflush(stdout);
}

static bool read_property(HDEVINFO set, SP_DEVINFO_DATA* did, DWORD prop, std::wstring& out)
{
    DWORD type = 0;
    DWORD size = 0;
    SetupDiGetDeviceRegistryPropertyW(set, did, prop, &type, NULL, 0, &size);
    if (size == 0)
    {
        return false;
    }

    std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 2, 0);
    if (!SetupDiGetDeviceRegistryPropertyW(set, did, prop, &type, (PBYTE)buffer.data(), (DWORD)(buffer.size() * sizeof(wchar_t)), &size))
    {
        return false;
    }

    out.assign(buffer.data());
    return true;
}

// Multi string helper: the property must end with two nulls.
static void set_device_icon(const std::wstring& hwid);

static bool write_hardware_ids(HDEVINFO set, SP_DEVINFO_DATA* did, const std::wstring& hwid)
{
    std::vector<wchar_t> ids(hwid.begin(), hwid.end());
    ids.push_back(0);
    ids.push_back(0);

    return SetupDiSetDeviceRegistryPropertyW(set, did, SPDRP_HARDWAREID, (const BYTE*)ids.data(),
        (DWORD)(ids.size() * sizeof(wchar_t))) != FALSE;
}

static int count_devices(const std::wstring& hwid, bool present_only)
{
    DWORD flags = DIGCF_ALLCLASSES | (present_only ? DIGCF_PRESENT : 0);
    HDEVINFO set = SetupDiGetClassDevsW(NULL, NULL, NULL, flags);
    if (set == INVALID_HANDLE_VALUE)
    {
        return -1;
    }

    int count = 0;
    SP_DEVINFO_DATA did = { sizeof(SP_DEVINFO_DATA) };
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &did); ++i)
    {
        std::wstring ids;
        if (read_property(set, &did, SPDRP_HARDWAREID, ids))
        {
            if (ids.find(hwid) != std::wstring::npos)
            {
                ++count;
            }
        }
    }

    SetupDiDestroyDeviceInfoList(set);
    return count;
}

static int do_install(const std::wstring& inf, const std::wstring& hwid)
{
    GUID class_guid = { 0 };
    wchar_t class_name[MAX_CLASS_NAME_LEN] = { 0 };
    if (!SetupDiGetINFClassW(inf.c_str(), &class_guid, class_name, MAX_CLASS_NAME_LEN, NULL))
    {
        say(L"error: cannot read the INF class (%lu)", GetLastError());
        return 3;
    }

    if (count_devices(hwid, false) > 0)
    {
        say(L"device %s already exists, reinstalling its driver", hwid.c_str());
        BOOL reboot = FALSE;
        if (!UpdateDriverForPlugAndPlayDevicesW(NULL, hwid.c_str(), inf.c_str(), INSTALLFLAG_FORCE, &reboot))
        {
            say(L"error: UpdateDriverForPlugAndPlayDevices failed (%lu)", GetLastError());
            return 6;
        }
        say(L"driver refreshed");
        return 0;
    }

    HDEVINFO set = SetupDiCreateDeviceInfoList(&class_guid, NULL);
    if (set == INVALID_HANDLE_VALUE)
    {
        say(L"error: SetupDiCreateDeviceInfoList failed (%lu)", GetLastError());
        return 3;
    }

    SP_DEVINFO_DATA did = { sizeof(SP_DEVINFO_DATA) };
    // devcon passes the class name here, not the hardware id: the instance id
    // becomes ROOT\<class>\NNNN and the hardware id is set as a property below.
    bool created = SetupDiCreateDeviceInfoW(set, class_name, &class_guid, NULL, NULL, DICD_GENERATE_ID, &did) != FALSE;
    const DWORD create_error = GetLastError();
    say(L"create device node %s: %s (%lu)", hwid.c_str(), created ? L"ok" : L"failed", create_error);
    if (created)
    {
        if (!write_hardware_ids(set, &did, hwid))
        {
            say(L"error: cannot set the hardware id (%lu)", GetLastError());
            SetupDiDestroyDeviceInfoList(set);
            return 4;
        }

        if (!SetupDiCallClassInstaller(DIF_REGISTERDEVICE, set, &did))
        {
            say(L"error: DIF_REGISTERDEVICE failed (%lu)", GetLastError());
            SetupDiDestroyDeviceInfoList(set);
            return 5;
        }

        say(L"device node %s created", hwid.c_str());
    }
    else if (create_error == ERROR_DEVINST_ALREADY_EXISTS || create_error == ERROR_OBJECT_ALREADY_EXISTS)
    {
        say(L"device node %s already exists, refreshing its driver", hwid.c_str());
    }
    else
    {
        say(L"error: cannot create the device node %s (%lu)", hwid.c_str(), create_error);
        say(L"present devices with that hardware id: %d", count_devices(hwid, false));
    }

    SetupDiDestroyDeviceInfoList(set);

    BOOL reboot = FALSE;
    if (!UpdateDriverForPlugAndPlayDevicesW(NULL, hwid.c_str(), inf.c_str(), INSTALLFLAG_FORCE, &reboot))
    {
        const DWORD error = GetLastError();
        say(L"error: UpdateDriverForPlugAndPlayDevices failed (%lu), devices found: %d", error, count_devices(hwid, false));
        return 6;
    }

    say(L"driver installed (reboot %s)", reboot ? L"required" : L"not required");

    set_device_icon(hwid);

    // Wait until the device is actually running so the caller can launch the
    // application right away.
    for (int i = 0; i < 40; ++i)
    {
        if (count_devices(hwid, true) > 0)
        {
            say(L"device %s is present", hwid.c_str());
            return 0;
        }
        Sleep(500);
    }

    say(L"warning: the device did not show up within 20 seconds");
    return 0;
}


// Points the device icon at our own executable instead of the logo baked into the
// signed fxvad.sys, which we cannot change without breaking its signature. The
// value lives in the device's "Device Parameters" key; Windows falls back to the
// driver icon if the path disappears (package moved or deleted).
static void set_device_icon(const std::wstring& hwid)
{
    wchar_t module[MAX_PATH] = { 0 };
    if (GetModuleFileNameW(NULL, module, MAX_PATH) == 0)
    {
        return;
    }

    std::wstring exe(module);
    const auto slash = exe.find_last_of(L"\\");
    if (slash == std::wstring::npos)
    {
        return;
    }

    const std::wstring icon_path = exe.substr(0, slash) + L"\\FxSound.exe,-1";

    HDEVINFO set = SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE)
    {
        return;
    }

    SP_DEVINFO_DATA did = { sizeof(SP_DEVINFO_DATA) };
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &did); ++i)
    {
        std::wstring ids;
        if (!read_property(set, &did, SPDRP_HARDWAREID, ids) || ids.find(hwid) == std::wstring::npos)
        {
            continue;
        }

        wchar_t instance[MAX_PATH] = { 0 };
        if (!SetupDiGetDeviceInstanceIdW(set, &did, instance, MAX_PATH, NULL))
        {
            continue;
        }

        const std::wstring key_path = std::wstring(L"SYSTEM\\CurrentControlSet\\Enum\\") + instance + L"\\Device Parameters";

        HKEY key = NULL;
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key_path.c_str(), 0, NULL, 0, KEY_SET_VALUE, NULL, &key, NULL) != ERROR_SUCCESS)
        {
            say(L"warning: cannot open %s for the device icon", key_path.c_str());
            continue;
        }

        if (RegSetValueExW(key, L"DeviceIcon", 0, REG_SZ, (const BYTE*)icon_path.c_str(),
                           (DWORD)((icon_path.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS)
        {
            say(L"device icon set to %s", icon_path.c_str());
        }

        RegCloseKey(key);
    }

    SetupDiDestroyDeviceInfoList(set);
}

static int do_remove(const std::wstring& hwid)
{
    HDEVINFO set = SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE)
    {
        say(L"error: SetupDiGetClassDevs failed (%lu)", GetLastError());
        return 3;
    }

    int removed = 0;
    SP_DEVINFO_DATA did = { sizeof(SP_DEVINFO_DATA) };
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &did); ++i)
    {
        std::wstring ids;
        if (!read_property(set, &did, SPDRP_HARDWAREID, ids) || ids.find(hwid) == std::wstring::npos)
        {
            continue;
        }

        SP_REMOVEDEVICE_PARAMS params = { 0 };
        params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
        params.ClassInstallHeader.InstallFunction = DIF_REMOVE;
        params.Scope = DI_REMOVEDEVICE_GLOBAL;

        if (SetupDiSetClassInstallParamsW(set, &did, &params.ClassInstallHeader, sizeof(params)) &&
            SetupDiCallClassInstaller(DIF_REMOVE, set, &did))
        {
            ++removed;
            say(L"device %s removed", hwid.c_str());
        }
        else
        {
            say(L"error: removing the device failed (%lu)", GetLastError());
        }
    }

    SetupDiDestroyDeviceInfoList(set);

    if (removed == 0)
    {
        say(L"no device %s was present", hwid.c_str());
    }

    return 0;
}

// Removes every MEDIA class device that looks like the FxSound virtual device -
// used by the leftover cleanup script, where the hardware id may come from the
// official installer (ROOT\MEDIA) as well as from ours (Root\FXVAD).
static const GUID kMediaClass = { 0x4d36e96c, 0xe325, 0x11ce, { 0xbf, 0xc1, 0x08, 0x00, 0x2b, 0xe1, 0x03, 0x18 } };

static int do_remove_all()
{
    HDEVINFO set = SetupDiGetClassDevsW(&kMediaClass, NULL, NULL, DIGCF_PRESENT);
    if (set == INVALID_HANDLE_VALUE)
    {
        say(L"error: cannot enumerate the MEDIA class (%lu)", GetLastError());
        return 3;
    }

    int removed = 0;
    SP_DEVINFO_DATA did = { sizeof(SP_DEVINFO_DATA) };
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &did); ++i)
    {
        std::wstring name;
        std::wstring ids;
        read_property(set, &did, SPDRP_FRIENDLYNAME, name);
        read_property(set, &did, SPDRP_HARDWAREID, ids);

        std::wstring haystack = name + L" " + ids;
        for (auto& ch : haystack)
        {
            ch = (wchar_t)towlower(ch);
        }

        if (haystack.find(L"fxsound") == std::wstring::npos && haystack.find(L"fxvad") == std::wstring::npos && haystack.find(L"dfx") == std::wstring::npos)
        {
            continue;
        }

        SP_REMOVEDEVICE_PARAMS params = { 0 };
        params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
        params.ClassInstallHeader.InstallFunction = DIF_REMOVE;
        params.Scope = DI_REMOVEDEVICE_GLOBAL;

        if (SetupDiSetClassInstallParamsW(set, &did, &params.ClassInstallHeader, sizeof(params)) &&
            SetupDiCallClassInstaller(DIF_REMOVE, set, &did))
        {
            ++removed;
            say(L"removed device: %s", name.c_str());
        }
        else
        {
            say(L"warning: cannot remove %s (%lu)", name.c_str(), GetLastError());
        }
    }

    SetupDiDestroyDeviceInfoList(set);

    if (removed == 0)
    {
        say(L"no FxSound device was found");
    }

    return 0;
}

// Removes the driver package that Windows published as oemNN.inf, matching it by
// the INF file name inside it. Deleting the package keeps a later reinstall from
// picking a stale copy out of the driver store.
static int do_remove_driver(const std::wstring& inf_file_name)
{
    wchar_t windows_dir[MAX_PATH] = { 0 };
    GetWindowsDirectoryW(windows_dir, MAX_PATH);

    std::wstring pattern = std::wstring(windows_dir) + L"\\INF\\oem*.inf";
    WIN32_FIND_DATAW found = { 0 };
    HANDLE search = FindFirstFileW(pattern.c_str(), &found);
    if (search == INVALID_HANDLE_VALUE)
    {
        say(L"no published driver package found");
        return 0;
    }

    std::wstring needle = inf_file_name;
    for (auto& ch : needle)
    {
        ch = (wchar_t)towlower(ch);
    }

    int removed = 0;
    do
    {
        std::wstring path = std::wstring(windows_dir) + L"\\INF\\" + found.cFileName;
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (file == INVALID_HANDLE_VALUE)
        {
            continue;
        }

        DWORD size = GetFileSize(file, NULL);
        std::vector<char> data(size + 1, 0);
        DWORD read = 0;
        ReadFile(file, data.data(), size, &read, NULL);
        CloseHandle(file);

        std::string content(data.data(), read);
        for (auto& ch : content)
        {
            ch = (char)tolower((unsigned char)ch);
        }

        std::string narrow(needle.begin(), needle.end());
        if (content.find(narrow) == std::string::npos)
        {
            continue;
        }

        if (SetupUninstallOEMInfW(found.cFileName, SUOI_FORCEDELETE, NULL))
        {
            ++removed;
            say(L"driver package %s removed", found.cFileName);
        }
        else
        {
            say(L"warning: cannot remove %s (%lu)", found.cFileName, GetLastError());
        }
    } while (FindNextFileW(search, &found));

    FindClose(search);

    if (removed == 0)
    {
        say(L"no driver package matched %s", inf_file_name.c_str());
    }

    return 0;
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2)
    {
        say(L"usage: DriverInstall.exe install <inf> <hwid> | remove <hwid> | status <hwid> | removeall | removedriver <inf>");
        return 2;
    }

    std::wstring action = argv[1];
    if (action == L"install")
    {
        if (argc < 4)
        {
            say(L"usage: DriverInstall.exe install <inf> <hwid>");
            return 2;
        }
        return do_install(argv[2], argv[3]);
    }

    if (action == L"remove")
    {
        if (argc < 3)
        {
            say(L"usage: DriverInstall.exe remove <hwid>");
            return 2;
        }
        return do_remove(argv[2]);
    }

    if (action == L"removeall")
    {
        return do_remove_all();
    }

    if (action == L"removedriver")
    {
        if (argc < 3)
        {
            say(L"usage: DriverInstall.exe removedriver <inf file name>");
            return 2;
        }
        return do_remove_driver(argv[2]);
    }

    if (action == L"status")
    {
        if (argc < 3)
        {
            say(L"usage: DriverInstall.exe status <hwid>");
            return 2;
        }
        const int present = count_devices(argv[2], true);
        say(L"%s present devices: %d", argv[2], present);
        return present > 0 ? 0 : 1;
    }

    say(L"unknown action: %s", argv[1]);
    return 2;
}
