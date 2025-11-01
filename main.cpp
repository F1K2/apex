// main.cpp
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>
#include "globals.hpp"
#include "overlay/HijackedOverlay.hpp"
#include "Entity.hpp"
#include "overlay/Menu.hpp"
#include "game/ESP.hpp"
#include "game/render.hpp"
#include "game/Config.hpp"

using namespace std;

int main()
{
    cout << "========================================" << endl;
    cout << "  Apex Legends External - Initializing" << endl;
    cout << "       Hijacked Overlay Method" << endl;
    cout << "========================================" << endl << endl;

    // Step 1: Initialize driver
    cout << "[1/5] Initializing driver..." << endl;
    if (!mem::find_driver())
    {
        cerr << "[!] Failed to initialize driver!" << endl;
        cerr << "[!] Make sure:" << endl;
        cerr << "    - Driver is loaded" << endl;
        cerr << "    - Running as Administrator" << endl;
        cerr << "    - Device name: {d6579ab0-c95b-4463-9135-41gbcf16e4eg}" << endl;
        system("pause");
        return -1;
    }
    cout << "[+] Driver connected successfully!" << endl << endl;

    // Step 2: Wait for game process
    cout << "[2/5] Waiting for game process..." << endl;
    DWORD PID = 0;
    int attempts = 0;

    while (!PID)
    {
        PID = mem::find_process(L"r5apex_dx12.exe");
        if (!PID)
        {
            attempts++;
            if (attempts % 5 == 0)
                cout << "[!] Still waiting for r5apex_dx12.exe... (" << attempts << " attempts)" << endl;
            Sleep(2000);
        }
    }

    system("cls");
    cout << "========================================" << endl;
    cout << "[+] Game process found!" << endl;
    cout << "[+] PID: " << dec << PID << " (0x" << hex << uppercase << PID << ")" << endl;
    cout << "========================================" << endl << endl;

    // Step 3: Set target process and fetch CR3
    cout << "[3/5] Setting target process and fetching CR3..." << endl;
    mem::process_id = PID;

    cr3 = mem::fetch_cr3();
    if (!cr3)
    {
        cerr << "[!] Failed to fetch CR3!" << endl;
        cerr << "[!] This is required for physical memory access" << endl;
        system("pause");
        return -1;
    }
    cout << "[+] Process set successfully!" << endl;
    cout << "[+] CR3 (Directory Base): 0x" << hex << uppercase << cr3 << endl << endl;

    // Step 4: Get module base address
    cout << "[4/5] Getting module base address..." << endl;
    cout << "[*] Trying driver method (find_image)..." << endl;

    GameBase = mem::find_image();

    if (!GameBase)
    {
        cerr << "[!] Failed to get module base address!" << endl;
        cerr << "[!] Possible causes:" << endl;
        cerr << "    - Anti-cheat is blocking the driver" << endl;
        cerr << "    - Wrong security code" << endl;
        cerr << "    - Driver not properly initialized" << endl;
        cerr << "    - Game protection active" << endl;

        cout << endl << "[*] Attempting simple read test..." << endl;
        int testValue = read<int>(0x10000);
        cout << "[*] Test read at 0x10000: " << testValue << endl;

        system("pause");
        return -1;
    }

    cout << "[+] Module Base: 0x" << hex << uppercase << GameBase << endl << endl;

    // Validate module base
    cout << "[*] Validating module base..." << endl;
    WORD dosSignature = read<WORD>(GameBase);

    if (dosSignature == 0x5A4D) // "MZ"
    {
        cout << "[+] Valid PE header detected (MZ signature)!" << endl;

        DWORD peOffset = read<DWORD>(GameBase + 0x3C);
        DWORD peSignature = read<DWORD>(GameBase + peOffset);

        if (peSignature == 0x00004550) // "PE\0\0"
        {
            cout << "[+] Valid PE signature confirmed!" << endl;
        }
    }
    else
    {
        cerr << "[!] WARNING: Invalid DOS signature (0x" << hex << dosSignature << ")" << endl;
        cerr << "[!] Module base might be incorrect!" << endl;
        cout << "[?] Continue anyway? (y/n): ";
        char choice;
        cin >> choice;
        if (choice != 'y' && choice != 'Y')
        {
            return -1;
        }
    }

    cout << endl << "========================================" << endl;
    cout << "  All systems operational!" << endl;
    cout << "========================================" << endl << endl;

    // Step 5: Wait for game window
    cout << "[5/5] Waiting for game window..." << endl;
    attempts = 0;

    while (!hwnd)
    {
        hwnd = FindWindowA("Respawn001", "Apex Legends");
        if (!hwnd)
        {
            attempts++;
            if (attempts % 10 == 0)
                cout << "[!] Still waiting for game window..." << endl;
            Sleep(1000);
        }
    }

    cout << "[+] Game window found!" << endl;
    cout << "[+] HWND: 0x" << hex << uppercase << hwnd << endl << endl;

    // Initialize hijacked overlay
    cout << "[*] Initializing hijacked overlay..." << endl;
    if (!HijackedOverlay::Initialize("Apex Legends", "Respawn001"))
    {
        cerr << "[!] Failed to initialize overlay!" << endl;
        cerr << "[!] Possible causes:" << endl;
        cerr << "    - DirectX 11 not available" << endl;
        cerr << "    - Failed to create transparent window" << endl;
        cerr << "    - DWM composition disabled" << endl;
        system("pause");
        return -1;
    }

    cout << "[+] Overlay initialized successfully!" << endl << endl;

    cout << "========================================" << endl;
    cout << "         Overlay is now active!" << endl;
    cout << "========================================" << endl;
    cout << "[*] Controls:" << endl;
    cout << "    - INSERT: Toggle menu" << endl;
    cout << "    - END: Exit program" << endl;
    cout << "========================================" << endl << endl;

    // Get screen size
    RECT rect;
    GetClientRect(GetForegroundWindow(), &rect);
    ScreenSize.x = static_cast<float>(rect.right - rect.left);
    ScreenSize.y = static_cast<float>(rect.bottom - rect.top);

    // Add initial log
    Menu::AddLog("[System] Overlay initialized successfully!");
    Menu::AddLog("[System] Press INSERT to toggle menu");

    // Main render loop
    cout << "[*] Starting render loop..." << endl;

    while (isRunning)
    {
        if (!HijackedOverlay::ProcessMessages())
        {
            cout << "[*] Received exit signal from window" << endl;
            break;
        }

        if (GetAsyncKeyState(VK_END) & 1)
        {
            cout << "[*] END key pressed, shutting down..." << endl;
            break;
        }

        HijackedOverlay::UpdateOverlayPosition();
        HijackedOverlay::BeginFrame();

        Menu::HandleInput();
        Menu::Draw();

        try
        {
            RenderESP();
        }
        catch (const exception& e)
        {
            cerr << "[!] Exception in RenderESP: " << e.what() << endl;
            Menu::AddLog("[ERROR] Exception: " + string(e.what()));
        }
        catch (...)
        {
            cerr << "[!] Unknown exception in RenderESP" << endl;
            Menu::AddLog("[ERROR] Unknown exception in RenderESP");
        }

        HijackedOverlay::EndFrame();
        this_thread::sleep_for(chrono::milliseconds(1));
    }

    cout << endl << "[*] Cleaning up resources..." << endl;
    HijackedOverlay::Cleanup();
    cout << "[+] Cleanup complete!" << endl;
    cout << "[+] Goodbye!" << endl;

    return 0;
}