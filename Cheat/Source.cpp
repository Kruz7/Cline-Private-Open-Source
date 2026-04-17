bool exitLoop = false;
bool isMenuVisible = true;
bool sizeChanged = false;
int maxPlayerCount = 500;
int loopDelay = 10;

#include <iostream>
#include <string>
#include <cstring>
#include <conio.h>
#include <thread>
#include <mjLib/mjLib.hpp>
#include <DirectX/D3D11.h>
#include <DirectX/D3DX11.h>
#include <XorStr/XorStr.hpp>

#define IMGUI_DEFINE_MATH_OPERATORS
#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_win32.h>
#include <ImGui/imgui_impl_dx11.h>
#include <ImGui/imgui_internal.h>
#include "DrawImGui.hpp"

#include "Game.hpp"
#include "Memory.hpp"
#include "Menu.hpp"
#include "SimpleMath.h"
#include "Cheat.hpp"
#include "Overlay.hpp"

HMODULE g_hModule = NULL;

void MainThread() {
    // FiveM'i bul - hemen
    Game.pID = FindGame();
    if (!Game.pID) {
        // 10 saniye bekle
        for (int i = 0; i < 100 && !Game.pID; i++) {
            Game.pID = FindGame();
            Sleep(100);
        }
    }
    
    if (!Game.pID) {
        MessageBoxA(NULL, "FiveM bulunamadi! Sunucuya baglanin.", "Nevers", MB_OK | MB_ICONERROR);
        return;
    }
    
    // Process'e baglan
    Game.hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, Game.pID);
    if (!Game.hProcess) {
        MessageBoxA(NULL, "FiveM'e baglanilamadi! Admin olarak calistir.", "Nevers", MB_OK | MB_ICONERROR);
        return;
    }

    // Pencereyi bul - farkli class adlarini dene
    const char* classNames[] = { "grcWindow", "FIVEM", "CEF", NULL };
    for (int i = 0; classNames[i] && !Game.hWnd; i++) {
        Game.hWnd = FindWindowA(classNames[i], NULL);
        if (Game.hWnd) {
            strncpy_s(Game.szWindowClass, classNames[i], 255);
        }
    }
    
    // Hala bulamadiysa EnumWindows ile dene
    if (!Game.hWnd) {
        EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
            DWORD pid;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid == Game.pID) {
                char className[256];
                GetClassNameA(hwnd, className, 256);
                if (IsWindowVisible(hwnd)) {
                    Game.hWnd = hwnd;
                    strncpy_s(Game.szWindowClass, className, 255);
                    return FALSE;
                }
            }
            return TRUE;
        }, 0);
    }
    
    if (!Game.hWnd) {
        MessageBoxA(NULL, "FiveM penceresi bulunamadi!", "Nevers", MB_OK | MB_ICONERROR);
        return;
    }
    
    Offsets.GameBase = GetBaseAddress();
    Offsets.CitizenPlayernamesBase = GetBaseAddress(XorString("citizen-playernames-five.dll"));
    ReadOffsets();
    
    // Basarili sesi
    Beep(800, 80); Beep(1000, 80); Beep(1200, 80);

    // Oyun tam yuklensin diye kisa bekle
    Sleep(2000);

    // Thread'leri baslat
    std::thread([&]() { UpdateOverlay(); }).detach();
    std::thread([&]() { UpdatePeds(); }).detach();
    std::thread([=]() { SetAim(); }).detach();
    std::thread([=]() { TriggerBot(); }).detach();
    std::thread([=]() { AddPlayerList(); }).detach();
    std::thread([=]() { Exploits(); }).detach();

    // Overlay olustur ve calistir
    while (!exitLoop) {
        if (CreateOverlay()) {
            OverlayMain();
        }
        Sleep(100);
    }

    FreeLibraryAndExitThread(g_hModule, 0);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)MainThread, nullptr, 0, nullptr);
        break;
    case DLL_PROCESS_DETACH:
        exitLoop = true;
        break;
    }
    return TRUE;
}
