// driver/Memory.hpp
#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>

// IOCTL codes
#define CODE_RW CTL_CODE(FILE_DEVICE_UNKNOWN, 0x47536, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CODE_BA CTL_CODE(FILE_DEVICE_UNKNOWN, 0x36236, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CODE_GET_GUARDED_REGION CTL_CODE(FILE_DEVICE_UNKNOWN, 0x13437, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CODE_GET_DIR_BASE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x13438, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define CODE_SECURITY 0x457c1d6

typedef struct _RW {
    INT32 security;
    INT32 process_id;
    ULONGLONG address;
    ULONGLONG buffer;
    ULONGLONG size;
    BOOLEAN write;
} RW, * PRW;

typedef struct _BA {
    INT32 security;
    INT32 process_id;
    ULONGLONG* address;
} BA, * PBA;

typedef struct _GA {
    INT32 security;
    ULONGLONG* address;
} GA, * PGA;

typedef struct _MEMORY_OPERATION_DATA {
    uint32_t pid;
    ULONGLONG* cr3;
} MEMORY_OPERATION_DATA, * PMEMORY_OPERATION_DATA;

namespace mem {
    inline HANDLE driver_handle = nullptr;
    inline INT32 process_id = 0;

    inline bool find_driver() {
        driver_handle = CreateFileW(L"\\\\.\\{d6579ab0-c95b-4463-9135-41gbcf16e4eg}",
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, 0, nullptr);

        return driver_handle && driver_handle != INVALID_HANDLE_VALUE;
    }

    inline void read_physical(PVOID address, PVOID buffer, DWORD size) {
        RW args = { CODE_SECURITY, process_id, (ULONGLONG)address, (ULONGLONG)buffer, size, FALSE };
        DeviceIoControl(driver_handle, CODE_RW, &args, sizeof(args), nullptr, 0, nullptr, nullptr);
    }

    inline void write_physical(PVOID address, PVOID buffer, DWORD size) {
        RW args = { CODE_SECURITY, process_id, (ULONGLONG)address, (ULONGLONG)buffer, size, TRUE };
        DeviceIoControl(driver_handle, CODE_RW, &args, sizeof(args), nullptr, 0, nullptr, nullptr);
    }

    inline uint64_t fetch_cr3() {
        uint64_t cr3_value = 0;
        MEMORY_OPERATION_DATA args = { (uint32_t)process_id, &cr3_value };
        DeviceIoControl(driver_handle, CODE_GET_DIR_BASE, &args, sizeof(args), nullptr, 0, nullptr, nullptr);
        return cr3_value;
    }

    inline uint64_t find_image() {
        uint64_t image_address = 0;
        BA args = { CODE_SECURITY, process_id, &image_address };
        DeviceIoControl(driver_handle, CODE_BA, &args, sizeof(args), nullptr, 0, nullptr, nullptr);
        return image_address;
    }

    inline uint64_t get_guarded_region() {
        uint64_t addr = 0;
        GA args = { CODE_SECURITY, &addr };
        DeviceIoControl(driver_handle, CODE_GET_GUARDED_REGION, &args, sizeof(args), nullptr, 0, nullptr, nullptr);
        return addr;
    }

    inline INT32 find_process(const wchar_t* name) {
        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return 0;

        if (Process32First(snap, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, name) == 0) {
                    process_id = pe.th32ProcessID;
                    CloseHandle(snap);
                    return pe.th32ProcessID;
                }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return 0;
    }
}

// === READ / WRITE TEMPLATES (EN DEHORS DU NAMESPACE) ===
template <typename T>
inline T read(uint64_t address) {
    T buffer{};
    mem::read_physical((PVOID)address, &buffer, sizeof(T));
    return buffer;
}

template <typename T>
inline void write(uint64_t address, const T& value) {
    mem::write_physical((PVOID)address, (PVOID)&value, sizeof(T));
}