#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <wincodec.h>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <tlhelp32.h>
#include <ctime>
#include <cmath>
#include <shellapi.h>
#include <shlobj.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

#define IMGUI_DEFINE_MATH_OPERATORS
#include "../Libraries/imgui/include/ImGui/imgui.h"
#include "../Libraries/imgui/include/ImGui/imgui_impl_win32.h"
#include "../Libraries/imgui/include/ImGui/imgui_impl_dx11.h"
#include "../Libraries/imgui/include/ImGui/imgui_internal.h"

#include "../Cheat/ClineLogo.hpp"
#include "EmbeddedDll.hpp"

ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
ID3D11ShaderResourceView* g_logoTexture = nullptr;
int g_logoWidth = 0, g_logoHeight = 0;

HWND g_hwnd = nullptr;
WNDCLASSEXW g_wc;
int g_width = 500, g_height = 550;

bool g_running = true;
int g_screen = 0;
char g_username[64] = "";
char g_password[64] = "";
std::string g_statusMessage = "";
bool g_statusError = false;
float g_animTime = 0.0f;
float g_transitionTime = 0.0f;
bool g_injected = false;
std::string g_tempDllPath = "";
std::string g_loggedUser = "";

// Basit admin sistemi - admin/admin123
const char* ADMIN_USERNAME = "admin";
const char* ADMIN_PASSWORD = "admin123";

struct Particle { float x, y, speed, size, alpha, twinkle; };
std::vector<Particle> g_particles;

// Basit kullanici yapisi
struct User {
    std::string username;
    bool isLoggedIn;
};

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Basit admin login kontrolu
bool CheckAdminLogin(const char* user, const char* pass) {
    return (strcmp(user, ADMIN_USERNAME) == 0 && strcmp(pass, ADMIN_PASSWORD) == 0);
}

bool LoadTextureFromMemory(const unsigned char* data, int dataSize, ID3D11ShaderResourceView** outSRV, int* outWidth, int* outHeight) {
    CoInitialize(NULL);
    IWICImagingFactory* pFactory = nullptr; IWICStream* pStream = nullptr;
    IWICBitmapDecoder* pDecoder = nullptr; IWICBitmapFrameDecode* pFrame = nullptr; IWICFormatConverter* pConverter = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory)))) return false;
    if (FAILED(pFactory->CreateStream(&pStream))) { pFactory->Release(); return false; }
    if (FAILED(pStream->InitializeFromMemory((BYTE*)data, dataSize))) { pStream->Release(); pFactory->Release(); return false; }
    if (FAILED(pFactory->CreateDecoderFromStream(pStream, NULL, WICDecodeMetadataCacheOnLoad, &pDecoder))) { pStream->Release(); pFactory->Release(); return false; }
    if (FAILED(pDecoder->GetFrame(0, &pFrame))) { pDecoder->Release(); pStream->Release(); pFactory->Release(); return false; }
    if (FAILED(pFactory->CreateFormatConverter(&pConverter))) { pFrame->Release(); pDecoder->Release(); pStream->Release(); pFactory->Release(); return false; }
    if (FAILED(pConverter->Initialize(pFrame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, NULL, 0.0f, WICBitmapPaletteTypeCustom))) { pConverter->Release(); pFrame->Release(); pDecoder->Release(); pStream->Release(); pFactory->Release(); return false; }
    UINT width, height; pConverter->GetSize(&width, &height);
    std::vector<BYTE> pixels(width * height * 4);
    pConverter->CopyPixels(NULL, width * 4, (UINT)pixels.size(), pixels.data());
    pConverter->Release(); pFrame->Release(); pDecoder->Release(); pStream->Release(); pFactory->Release();
    D3D11_TEXTURE2D_DESC desc = {}; desc.Width = width; desc.Height = height; desc.MipLevels = 1; desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1; desc.Usage = D3D11_USAGE_DEFAULT; desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA subResource = {}; subResource.pSysMem = pixels.data(); subResource.SysMemPitch = width * 4;
    ID3D11Texture2D* pTexture = nullptr;
    if (FAILED(g_pd3dDevice->CreateTexture2D(&desc, &subResource, &pTexture))) return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {}; srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; srvDesc.Texture2D.MipLevels = 1;
    HRESULT hr = g_pd3dDevice->CreateShaderResourceView(pTexture, &srvDesc, outSRV);
    pTexture->Release(); *outWidth = width; *outHeight = height;
    return SUCCEEDED(hr);
}

DWORD GetFiveMProcessId() {
    const char* processes[] = { "FiveM_b3258_GTAProcess.exe", "FiveM_b3095_GTAProcess.exe", "FiveM_b2944_GTAProcess.exe", 
        "FiveM_b2802_GTAProcess.exe", "FiveM_b2699_GTAProcess.exe", "FiveM_b2612_GTAProcess.exe", "FiveM_b2545_GTAProcess.exe", 
        "FiveM_b2372_GTAProcess.exe", "FiveM_b2189_GTAProcess.exe", "FiveM_b1604_GTAProcess.exe", "FiveM_GTAProcess.exe", 
        "GTAProcess.exe", "GTA5.exe", "FiveM.exe" };
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe32; pe32.dwSize = sizeof(PROCESSENTRY32W);
        if (Process32FirstW(snapshot, &pe32)) {
            do { 
                for (const char* proc : processes) { 
                    wchar_t wProc[MAX_PATH];
                    MultiByteToWideChar(CP_ACP, 0, proc, -1, wProc, MAX_PATH);
                    if (_wcsicmp(pe32.szExeFile, wProc) == 0) { 
                        CloseHandle(snapshot); 
                        return pe32.th32ProcessID; 
                    } 
                }
            } while (Process32NextW(snapshot, &pe32));
        } CloseHandle(snapshot);
    } return 0;
}

HMODULE g_loadedDll = NULL;
std::string GetHiddenDllPath() {
    char winDir[MAX_PATH];
    GetWindowsDirectoryA(winDir, MAX_PATH);
    return std::string(winDir) + "\\System32\\wbem\\en-US\\mofcomp.dll.mui";
}

bool InjectToFiveM() {
    DWORD pid = GetFiveMProcessId();
    if (pid == 0) { g_statusMessage = "FiveM bulunamadi!"; g_statusError = true; return false; }
    if (g_injected) { g_statusMessage = "Zaten yuklendi!"; g_statusError = false; return true; }
    
    std::string hiddenDll = GetHiddenDllPath();
    bool useHiddenDll = false;
    
    if (GetFileAttributesA(hiddenDll.c_str()) != INVALID_FILE_ATTRIBUTES) {
        useHiddenDll = true;
    }
    
    char envPath[MAX_PATH] = {0};
    if (GetEnvironmentVariableA("GAME_MODULE_PATH", envPath, MAX_PATH) > 0) {
        if (GetFileAttributesA(envPath) != INVALID_FILE_ATTRIBUTES) {
            hiddenDll = envPath;
            useHiddenDll = true;
        }
    }
    
    char tempPath[MAX_PATH]; GetTempPathA(MAX_PATH, tempPath);
    srand((unsigned)time(NULL) ^ GetTickCount());
    std::string randomName; const char* chars = "abcdefghijklmnopqrstuvwxyz0123456789";
    for (int i = 0; i < 12; i++) randomName += chars[rand() % 36];
    g_tempDllPath = std::string(tempPath) + randomName + ".dll";
    
    if (useHiddenDll) {
        if (!CopyFileA(hiddenDll.c_str(), g_tempDllPath.c_str(), FALSE)) {
            g_statusMessage = "DLL kopyalama hatasi!"; g_statusError = true; return false;
        }
    } else {
        std::ofstream file(g_tempDllPath, std::ios::binary);
        if (!file.is_open()) { g_statusMessage = "DLL yazma hatasi!"; g_statusError = true; return false; }
        file.write((char*)g_embeddedDll, g_embeddedDllSize); file.close();
    }
    
    g_loadedDll = LoadLibraryA(g_tempDllPath.c_str());
    if (!g_loadedDll) { g_statusMessage = "DLL yukleme hatasi!"; g_statusError = true; DeleteFileA(g_tempDllPath.c_str()); return false; }
    g_injected = true; g_statusMessage = "YUKLENDI! Menu: INSERT"; g_statusError = false;
    Beep(800, 80); Beep(1000, 80); Beep(1200, 80);
    ShowWindow(g_hwnd, SW_HIDE);
    return true;
}

void DoBypass() {
    if (!g_tempDllPath.empty()) { 
        if (g_loadedDll) {
            FreeLibrary(g_loadedDll);
            g_loadedDll = NULL;
        }
        SetFileAttributesA(g_tempDllPath.c_str(), FILE_ATTRIBUTE_NORMAL); 
        DeleteFileA(g_tempDllPath.c_str()); 
        g_tempDllPath = "";
    }
    g_injected = false;
    g_running = false;
}

void InitParticles() {
    srand((unsigned)time(NULL));
    for (int i = 0; i < 50; i++) {
        Particle p; p.x = (float)(rand() % g_width); p.y = (float)(rand() % g_height);
        p.speed = 0.15f + (rand() % 100) / 300.0f; p.size = 1.0f + (rand() % 15) / 10.0f;
        p.alpha = 0.2f + (rand() % 40) / 100.0f; p.twinkle = (rand() % 100) / 100.0f * 6.28f;
        g_particles.push_back(p);
    }
}
void DrawParticles(ImDrawList* dl, float dt) {
    for (auto& p : g_particles) {
        p.y += p.speed; p.x += sinf(p.y * 0.01f + p.twinkle) * 0.15f; p.twinkle += dt;
        if (p.y > g_height + 10) { p.y = -10; p.x = (float)(rand() % g_width); }
        float tw = 0.5f + 0.5f * sinf(p.twinkle * 2.0f);
        dl->AddCircleFilled(ImVec2(p.x, p.y), p.size, IM_COL32(255, 255, 255, (int)(p.alpha * tw * 255)));
    }
}

void RenderLoginUI() {
    ImGuiIO& io = ImGui::GetIO(); ImDrawList* dl = ImGui::GetBackgroundDrawList(); g_animTime += io.DeltaTime;
    dl->AddRectFilledMultiColor(ImVec2(0,0), ImVec2((float)g_width,(float)g_height), IM_COL32(20,20,30,255), IM_COL32(20,20,30,255), IM_COL32(30,30,45,255), IM_COL32(30,30,45,255));
    DrawParticles(dl, io.DeltaTime);
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImVec2((float)g_width,(float)g_height));
    ImGui::Begin("##Login", nullptr, ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground);
    
    float logoScale = 0.65f, logoW = g_logoWidth * logoScale, logoH = g_logoHeight * logoScale;
    float logoX = (g_width - logoW) / 2, logoY = 35;
    if (g_logoTexture) {
        float pulse = 0.8f + 0.2f * sinf(g_animTime * 2.0f);
        for (int i = 2; i >= 0; i--) { float spread = (float)i * 3.0f;
            dl->AddRectFilled(ImVec2(logoX-spread,logoY-spread), ImVec2(logoX+logoW+spread,logoY+logoH+spread), IM_COL32(70,70,180,(int)(25*pulse*(1.0f-i/2.0f))), 8.0f);
        }
        ImGui::SetCursorPos(ImVec2(logoX, logoY)); ImGui::Image((ImTextureID)g_logoTexture, ImVec2(logoW, logoH));
    }
    float textY = logoY + logoH + 8;
    ImVec2 privSize = ImGui::CalcTextSize("Private"); ImGui::SetCursorPos(ImVec2((g_width-privSize.x)/2, textY)); ImGui::TextColored(ImVec4(0.65f,0.65f,0.75f,1), "Private");
    float lineY = textY + 30; dl->AddLine(ImVec2(60,lineY), ImVec2(g_width-60,lineY), IM_COL32(90,90,110,80), 1.0f);
    float joinY = lineY + 20; ImGui::SetCursorPos(ImVec2((g_width-50)/2, joinY)); ImGui::TextColored(ImVec4(0.45f,0.45f,0.65f,1), "LOGIN");
    
    float inputW = 280, inputX = (g_width-inputW)/2, inputY = joinY + 35;
    ImGui::SetCursorPos(ImVec2(inputX, inputY)); ImGui::PushItemWidth(inputW);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14,11)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4); ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.5f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f,0.08f,0.12f,1)); ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.25f,0.25f,0.4f,1));
    ImGui::InputTextWithHint("##user", "Kullanici Adi", g_username, sizeof(g_username));
    ImGui::SetCursorPos(ImVec2(inputX, inputY+50)); ImGui::InputTextWithHint("##pass", "Sifre", g_password, sizeof(g_password), ImGuiInputTextFlags_Password);
    ImGui::PopStyleColor(2); ImGui::PopStyleVar(3); ImGui::PopItemWidth();

    float btnW = 140, btnH = 38, btnX = (g_width-btnW)/2, btnY = inputY + 115;
    ImGui::SetCursorPos(ImVec2(btnX, btnY)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f,0.12f,0.2f,1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f,0.2f,0.35f,1)); ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f,0.08f,0.15f,1));
    if (ImGui::Button("Giris", ImVec2(btnW, btnH))) {
        if (CheckAdminLogin(g_username, g_password)) {
            g_loggedUser = g_username;
            g_screen = 1; 
            g_transitionTime = 0; 
            g_statusMessage = ""; 
            Beep(800,80); 
        } else {
            g_statusMessage = "Hatali kullanici adi veya sifre!"; 
            g_statusError = true; 
            Beep(300,150);
        }
    }
    ImGui::PopStyleColor(3); ImGui::PopStyleVar();
    if (!g_statusMessage.empty()) { ImVec2 msgSize = ImGui::CalcTextSize(g_statusMessage.c_str());
        ImGui::SetCursorPos(ImVec2((g_width-msgSize.x)/2, btnY+55)); ImGui::TextColored(g_statusError ? ImVec4(1,0.35f,0.35f,1) : ImVec4(0.35f,1,0.5f,1), g_statusMessage.c_str()); }
    ImGui::End();
}

void RenderWelcomeUI() {
    ImGuiIO& io = ImGui::GetIO(); ImDrawList* dl = ImGui::GetBackgroundDrawList(); g_animTime += io.DeltaTime; g_transitionTime += io.DeltaTime;
    dl->AddRectFilledMultiColor(ImVec2(0,0), ImVec2((float)g_width,(float)g_height), IM_COL32(20,20,30,255), IM_COL32(20,20,30,255), IM_COL32(30,30,45,255), IM_COL32(30,30,45,255));
    DrawParticles(dl, io.DeltaTime);
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImVec2((float)g_width,(float)g_height));
    ImGui::Begin("##Welcome", nullptr, ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground);
    float centerY = g_height/2.0f - 60, alpha = g_transitionTime < 0.5f ? g_transitionTime * 2.0f : 1.0f;
    
    ImVec2 welcomeSize = ImGui::CalcTextSize("Hosgeldin,");
    ImGui::SetCursorPos(ImVec2((g_width-welcomeSize.x)/2, centerY)); 
    ImGui::TextColored(ImVec4(0.7f,0.7f,0.8f,alpha), "Hosgeldin,");
    
    float nameY = centerY + 35;
    std::string displayName = g_loggedUser.empty() ? "User" : g_loggedUser;
    ImVec2 nameSize = ImGui::CalcTextSize(displayName.c_str());
    float nameX = (g_width - nameSize.x * 1.5f) / 2;
    if (nameX < 10) nameX = 10;
    float cs = sinf(g_animTime*2.0f);
    ImGui::SetCursorPos(ImVec2(nameX, nameY));
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextColored(ImVec4(0.3f + cs*0.08f, 0.7f + cs*0.12f, 1.0f, alpha), "%s", displayName.c_str());
    ImGui::SetWindowFontScale(1.0f);
    
    std::string welcomeText = "Basariyla giris yapildi!";
    ImVec2 welcomeSize2 = ImGui::CalcTextSize(welcomeText.c_str());
    ImGui::SetCursorPos(ImVec2((g_width-welcomeSize2.x)/2, nameY + 50)); 
    ImGui::TextColored(ImVec4(0.5f,0.8f,0.5f,alpha), "%s", welcomeText.c_str());
    
    float dotY = nameY + 80; 
    int dotCount = ((int)(g_transitionTime*3))%4; 
    std::string dots(dotCount, '.');
    std::string fullText = "Yukleniyor" + dots;
    ImVec2 loadSize = ImGui::CalcTextSize(fullText.c_str());
    ImGui::SetCursorPos(ImVec2((g_width-loadSize.x)/2, dotY)); 
    ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,alpha*0.8f), "%s", fullText.c_str());
    
    if (g_transitionTime > 2.0f) g_screen = 2;
    ImGui::End();
}

void RenderMainPanelUI() {
    ImGuiIO& io = ImGui::GetIO(); ImDrawList* dl = ImGui::GetBackgroundDrawList(); g_animTime += io.DeltaTime;
    dl->AddRectFilledMultiColor(ImVec2(0,0), ImVec2((float)g_width,(float)g_height), IM_COL32(38,38,45,255), IM_COL32(38,38,45,255), IM_COL32(48,48,55,255), IM_COL32(48,48,55,255));
    dl->AddRect(ImVec2(12,12), ImVec2((float)g_width-12,(float)g_height-12), IM_COL32(75,75,90,140), 6, 0, 2);
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImVec2((float)g_width,(float)g_height));
    ImGui::Begin("##Panel", nullptr, ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground);
    
    float logoScale = 0.55f, logoW = g_logoWidth*logoScale, logoH = g_logoHeight*logoScale, logoX = (g_width-logoW)/2, logoY = 25;
    if (g_logoTexture) {
        dl->AddRect(ImVec2(logoX-18,logoY-8), ImVec2(logoX+logoW+18,logoY+logoH+28), IM_COL32(95,95,110,130), 12, 0, 2);
        ImGui::SetCursorPos(ImVec2(logoX, logoY)); ImGui::Image((ImTextureID)g_logoTexture, ImVec2(logoW, logoH));
        ImGui::SetCursorPos(ImVec2((g_width-60)/2, logoY+logoH+4)); ImGui::TextColored(ImVec4(0.65f,0.65f,0.75f,1), "Private");
    }
    
    float infoY = logoY + logoH + 30;
    std::string displayUser = g_loggedUser.empty() ? "User" : g_loggedUser;
    std::string userInfo = "Kullanici: " + displayUser;
    ImVec2 userSize = ImGui::CalcTextSize(userInfo.c_str());
    ImGui::SetCursorPos(ImVec2((g_width-userSize.x)/2, infoY)); 
    ImGui::TextColored(ImVec4(0.6f,0.6f,0.7f,1), "%s", userInfo.c_str());
    
    std::string statusText = "Hosgeldiniz!";
    ImVec2 statusSize = ImGui::CalcTextSize(statusText.c_str());
    ImGui::SetCursorPos(ImVec2((g_width-statusSize.x)/2, infoY + 22)); 
    ImGui::TextColored(ImVec4(0.4f,0.9f,0.5f,1), "%s", statusText.c_str());
    
    float lineY = infoY + 50; dl->AddLine(ImVec2(28,lineY), ImVec2((float)g_width-28,lineY), IM_COL32(95,95,110,120), 1);
    float btnW = 280, btnH = 52, btnX = (g_width-btnW)/2, injectY = lineY + 20;
    
    ImGui::SetCursorPos(ImVec2(btnX, injectY)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6); ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f,0.5f,0.3f,1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f,0.6f,0.4f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f,0.45f,0.25f,1)); ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.3f,0.6f,0.4f,1));
    if (ImGui::Button("INJECT", ImVec2(btnW, btnH))) { InjectToFiveM(); }
    ImGui::PopStyleColor(4); ImGui::PopStyleVar(2);

    float bypassY = injectY + btnH + 20;
    ImGui::SetCursorPos(ImVec2(btnX, bypassY)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6); ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.5f,0.3f,0.3f,1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.6f,0.4f,0.4f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.45f,0.25f,0.25f,1)); ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.6f,0.4f,0.4f,1));
    if (ImGui::Button("BYPASS", ImVec2(btnW, btnH))) { DoBypass(); }
    ImGui::PopStyleColor(4); ImGui::PopStyleVar(2);
    
    if (!g_statusMessage.empty()) { 
        float msgY = bypassY + btnH + 25;
        ImVec2 msgSize = ImGui::CalcTextSize(g_statusMessage.c_str());
        ImGui::SetCursorPos(ImVec2((g_width-msgSize.x)/2, msgY)); 
        ImGui::TextColored(g_statusError ? ImVec4(1,0.4f,0.4f,1) : ImVec4(0.4f,1,0.6f,1), "%s", g_statusMessage.c_str()); 
    }
    ImGui::SetCursorPos(ImVec2((g_width-180)/2.0f, (float)g_height-38)); ImGui::TextColored(ImVec4(0.38f,0.38f,0.45f,0.55f), "Private | v1.0");
    ImGui::End();
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd = {}; sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60; sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 }; D3D_FEATURE_LEVEL fl;
    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, levels, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &fl, &g_pd3dDeviceContext) != S_OK) return false;
    CreateRenderTarget(); return true;
}
void CleanupDeviceD3D() { CleanupRenderTarget(); if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; } if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; } }
void CreateRenderTarget() { ID3D11Texture2D* pBB; g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBB)); g_pd3dDevice->CreateRenderTargetView(pBB, NULL, &g_mainRenderTargetView); pBB->Release(); }
void CleanupRenderTarget() { if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; } }
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_SIZE: if (g_pd3dDevice && wParam != SIZE_MINIMIZED) { CleanupRenderTarget(); g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0); CreateRenderTarget(); } return 0;
    case WM_DESTROY: g_running = false; PostQuitMessage(0); return 0;
    } return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    ZeroMemory(&g_wc, sizeof(g_wc));
    g_wc.cbSize = sizeof(WNDCLASSEXW);
    g_wc.style = CS_CLASSDC;
    g_wc.lpfnWndProc = WndProc;
    g_wc.hInstance = GetModuleHandle(NULL);
    g_wc.lpszClassName = L"GameLauncher";
    if (!RegisterClassExW(&g_wc)) { MessageBoxA(NULL, "RegisterClassEx failed", "Error", MB_OK); return 1; }
    RECT desktop; GetWindowRect(GetDesktopWindow(), &desktop);
    g_hwnd = CreateWindowExW(0, L"GameLauncher", L"Game Launcher", WS_POPUP, (desktop.right-g_width)/2, (desktop.bottom-g_height)/2, g_width, g_height, NULL, NULL, g_wc.hInstance, NULL);
    if (!g_hwnd) { MessageBoxA(NULL, "CreateWindow failed", "Error", MB_OK); return 1; }
    if (!CreateDeviceD3D(g_hwnd)) { MessageBoxA(NULL, "CreateDeviceD3D failed", "Error", MB_OK); CleanupDeviceD3D(); UnregisterClassW(g_wc.lpszClassName, g_wc.hInstance); return 1; }
    ShowWindow(g_hwnd, SW_SHOWDEFAULT); UpdateWindow(g_hwnd);
    IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO(); io.IniFilename = nullptr;
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0; style.FrameRounding = 4; style.GrabRounding = 4;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f,0.08f,0.12f,1);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f,0.12f,0.18f,1);
    style.Colors[ImGuiCol_Button] = ImVec4(0.15f,0.15f,0.25f,1);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f,0.25f,0.4f,1);
    ImGui_ImplWin32_Init(g_hwnd); ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 17.0f);
    LoadTextureFromMemory(ClineLogo, sizeof(ClineLogo), &g_logoTexture, &g_logoWidth, &g_logoHeight);
    InitParticles();
    MSG msg; ZeroMemory(&msg, sizeof(msg));
    while (g_running && msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); continue; }
        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
        switch (g_screen) { case 0: RenderLoginUI(); break; case 1: RenderWelcomeUI(); break; case 2: RenderMainPanelUI(); break; }
        ImGui::Render();
        const float cc[4] = {0.08f,0.08f,0.12f,1};
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, cc);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);
    }
    if (g_loadedDll) FreeLibrary(g_loadedDll);
    if (!g_tempDllPath.empty()) { SetFileAttributesA(g_tempDllPath.c_str(), FILE_ATTRIBUTE_NORMAL); DeleteFileA(g_tempDllPath.c_str()); }
    if (g_logoTexture) g_logoTexture->Release();
    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
    CleanupDeviceD3D(); DestroyWindow(g_hwnd); UnregisterClassW(g_wc.lpszClassName, g_wc.hInstance);
    return 0;
}
