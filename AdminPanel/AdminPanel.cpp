#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <string>
#include <vector>
#include <fstream>
#include <ctime>
#include <algorithm>
#include <shlobj.h>
#include <cmath>

#pragma comment(lib, "d3d11.lib")

#define IMGUI_DEFINE_MATH_OPERATORS
#include "../Libraries/imgui/include/ImGui/imgui.h"
#include "../Libraries/imgui/include/ImGui/imgui_impl_win32.h"
#include "../Libraries/imgui/include/ImGui/imgui_impl_dx11.h"
#include "../Libraries/imgui/include/ImGui/imgui_internal.h"

const char* ADMIN_USER = "admin";
const char* ADMIN_PASS = "admin123";

ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

HWND g_hwnd = nullptr;
WNDCLASSEXW g_wc;
bool g_running = true;
int g_width = 950, g_height = 650;
int g_screen = 0;
float g_animTime = 0.0f;

char g_adminUser[64] = "";
char g_adminPass[64] = "";
std::string g_loginError = "";

struct License {
    std::string username;
    std::string password;
    std::string hwid;
    int daysLeft;
    bool banned;
    bool hwidBanned;
    time_t createdAt;
    time_t firstLogin;
};

std::vector<License> g_licenses;
int g_selectedLicense = -1;
char g_newUsername[64] = "";
char g_newPassword[64] = "";
int g_newDuration = 30;
char g_searchBuffer[64] = "";
int g_addDays = 30;

struct Particle { float x, y, speed, size, alpha; };
std::vector<Particle> g_particles;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

std::string GetDataPath() {
    char path[MAX_PATH];
    SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, path);
    return std::string(path) + "\\CLINE\\licenses.dat";
}

std::string GeneratePassword() {
    const char* chars = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghjkmnpqrstuvwxyz23456789";
    std::string pass;
    srand((unsigned)time(NULL) ^ GetTickCount());
    for (int i = 0; i < 16; i++) pass += chars[rand() % 54];
    return pass;
}

void SaveLicenses() {
    std::string dir = GetDataPath();
    dir = dir.substr(0, dir.find_last_of('\\'));
    CreateDirectoryA(dir.c_str(), NULL);
    std::ofstream file(GetDataPath(), std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return;
    
    int count = (int)g_licenses.size();
    file.write((char*)&count, sizeof(int));
    
    for (auto& lic : g_licenses) {
        int len = (int)lic.username.size();
        file.write((char*)&len, sizeof(int));
        file.write(lic.username.c_str(), len);
        
        len = (int)lic.password.size();
        file.write((char*)&len, sizeof(int));
        file.write(lic.password.c_str(), len);
        
        len = (int)lic.hwid.size();
        file.write((char*)&len, sizeof(int));
        if (len > 0) file.write(lic.hwid.c_str(), len);
        
        file.write((char*)&lic.daysLeft, sizeof(int));
        
        int banned = lic.banned ? 1 : 0;
        int hwidBanned = lic.hwidBanned ? 1 : 0;
        file.write((char*)&banned, sizeof(int));
        file.write((char*)&hwidBanned, sizeof(int));
        
        long long createdAt = (long long)lic.createdAt;
        long long firstLogin = (long long)lic.firstLogin;
        file.write((char*)&createdAt, sizeof(long long));
        file.write((char*)&firstLogin, sizeof(long long));
    }
    file.close();
}

void LoadLicenses() {
    g_licenses.clear();
    std::ifstream file(GetDataPath(), std::ios::binary);
    if (!file.is_open()) return;
    
    int count = 0;
    file.read((char*)&count, sizeof(int));
    if (count < 0 || count > 10000) { file.close(); return; }
    
    for (int i = 0; i < count && file.good(); i++) {
        License lic;
        int len = 0;
        
        file.read((char*)&len, sizeof(int));
        if (len < 0 || len > 1000) break;
        lic.username.resize(len);
        if (len > 0) file.read(&lic.username[0], len);
        
        file.read((char*)&len, sizeof(int));
        if (len < 0 || len > 1000) break;
        lic.password.resize(len);
        if (len > 0) file.read(&lic.password[0], len);
        
        file.read((char*)&len, sizeof(int));
        if (len < 0 || len > 1000) break;
        lic.hwid.resize(len);
        if (len > 0) file.read(&lic.hwid[0], len);
        
        file.read((char*)&lic.daysLeft, sizeof(int));
        
        int banned = 0, hwidBanned = 0;
        file.read((char*)&banned, sizeof(int));
        file.read((char*)&hwidBanned, sizeof(int));
        lic.banned = (banned != 0);
        lic.hwidBanned = (hwidBanned != 0);
        
        long long createdAt = 0, firstLogin = 0;
        file.read((char*)&createdAt, sizeof(long long));
        file.read((char*)&firstLogin, sizeof(long long));
        lic.createdAt = (time_t)createdAt;
        lic.firstLogin = (time_t)firstLogin;
        
        if (file.good()) g_licenses.push_back(lic);
    }
    file.close();
}

std::string FormatTime(time_t t) {
    if (t == 0) return "-";
    char buf[32]; struct tm tm; localtime_s(&tm, &t);
    strftime(buf, sizeof(buf), "%d/%m/%y %H:%M", &tm);
    return buf;
}

std::string GetRemainingStr(License& lic) {
    if (lic.daysLeft == -1) return "LIFETIME";
    if (lic.firstLogin == 0) return std::to_string(lic.daysLeft) + " Gun (Bekliyor)";
    time_t expireTime = lic.firstLogin + (lic.daysLeft * 86400);
    time_t now = time(NULL);
    if (now >= expireTime) return "SURESI DOLDU";
    int remaining = (int)(expireTime - now);
    int days = remaining / 86400;
    int hours = (remaining % 86400) / 3600;
    int mins = (remaining % 3600) / 60;
    int secs = remaining % 60;
    char buf[64];
    sprintf_s(buf, "%d Gun %02d:%02d:%02d", days, hours, mins, secs);
    return buf;
}

void CopyToClipboard(const std::string& text) {
    OpenClipboard(g_hwnd); EmptyClipboard();
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, text.size()+1);
    memcpy(GlobalLock(hg), text.c_str(), text.size()+1);
    GlobalUnlock(hg); SetClipboardData(CF_TEXT, hg); CloseClipboard();
}

void InitParticles() {
    srand((unsigned)time(NULL));
    for (int i = 0; i < 40; i++) {
        Particle p;
        p.x = (float)(rand() % g_width); p.y = (float)(rand() % g_height);
        p.speed = 0.1f + (rand() % 100) / 400.0f; p.size = 1.0f + (rand() % 20) / 10.0f;
        p.alpha = 0.15f + (rand() % 30) / 100.0f;
        g_particles.push_back(p);
    }
}

void DrawParticles(ImDrawList* dl, float dt) {
    for (auto& p : g_particles) {
        p.y += p.speed; p.x += sinf(p.y * 0.01f) * 0.1f;
        if (p.y > g_height + 10) { p.y = -10; p.x = (float)(rand() % g_width); }
        dl->AddCircleFilled(ImVec2(p.x, p.y), p.size, IM_COL32(100, 150, 255, (int)(p.alpha * 255)));
    }
}

// ==================== Login UI ====================
void RenderLoginUI() {
    ImGuiIO& io = ImGui::GetIO(); ImDrawList* dl = ImGui::GetBackgroundDrawList(); g_animTime += io.DeltaTime;
    dl->AddRectFilledMultiColor(ImVec2(0,0), ImVec2((float)g_width,(float)g_height), IM_COL32(15,15,25,255), IM_COL32(15,15,25,255), IM_COL32(25,25,40,255), IM_COL32(25,25,40,255));
    DrawParticles(dl, io.DeltaTime);
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImVec2((float)g_width,(float)g_height));
    ImGui::Begin("##Login", nullptr, ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground);
    
    float centerX = g_width / 2.0f, centerY = g_height / 2.0f - 50;
    float pulse = 0.7f + 0.3f * sinf(g_animTime * 2.0f);
    ImGui::SetCursorPos(ImVec2(centerX - 120, centerY - 100));
    ImGui::SetWindowFontScale(1.4f);
    ImGui::TextColored(ImVec4(0.4f, 0.6f, 0.95f, pulse), "CLINE Admin Panel");
    ImGui::SetWindowFontScale(1.0f);
    
    float boxW = 320, boxH = 220, boxX = centerX - boxW/2, boxY = centerY - 30;
    dl->AddRectFilled(ImVec2(boxX, boxY), ImVec2(boxX+boxW, boxY+boxH), IM_COL32(20,20,35,240), 8);
    dl->AddRect(ImVec2(boxX, boxY), ImVec2(boxX+boxW, boxY+boxH), IM_COL32(60,80,140,150), 8, 0, 2);
    
    float inputW = 260, inputX = centerX - inputW/2;
    ImGui::SetCursorPos(ImVec2(inputX, boxY + 30)); ImGui::PushItemWidth(inputW);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 10)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f,0.1f,0.15f,1));
    ImGui::InputTextWithHint("##user", "Admin Kullanici Adi", g_adminUser, sizeof(g_adminUser));
    ImGui::SetCursorPos(ImVec2(inputX, boxY + 85));
    ImGui::InputTextWithHint("##pass", "Admin Sifre", g_adminPass, sizeof(g_adminPass), ImGuiInputTextFlags_Password);
    ImGui::PopStyleColor(); ImGui::PopStyleVar(2); ImGui::PopItemWidth();
    
    float btnW = 260, btnH = 40;
    ImGui::SetCursorPos(ImVec2(centerX - btnW/2, boxY + 145)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f,0.35f,0.6f,1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f,0.45f,0.7f,1));
    if (ImGui::Button("Giris Yap", ImVec2(btnW, btnH))) {
        if (strcmp(g_adminUser, ADMIN_USER) == 0 && strcmp(g_adminPass, ADMIN_PASS) == 0) {
            g_screen = 1; g_loginError = ""; LoadLicenses();
        } else { g_loginError = "Hatali kullanici adi veya sifre!"; Beep(300, 100); }
    }
    ImGui::PopStyleColor(2); ImGui::PopStyleVar();
    
    if (!g_loginError.empty()) {
        ImGui::SetCursorPos(ImVec2(centerX - (float)g_loginError.length()*4, boxY + 195));
        ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), g_loginError.c_str());
    }
    ImGui::SetCursorPos(ImVec2(centerX - 100, g_height - 35));
    ImGui::TextColored(ImVec4(0.35f, 0.35f, 0.45f, 0.6f), "CLINE Private+ | Admin Only");
    ImGui::End();
}

// ==================== Panel UI ====================
void RenderPanelUI() {
    ImGuiIO& io = ImGui::GetIO(); ImDrawList* dl = ImGui::GetBackgroundDrawList(); g_animTime += io.DeltaTime;
    dl->AddRectFilledMultiColor(ImVec2(0,0), ImVec2((float)g_width,(float)g_height), IM_COL32(18,18,28,255), IM_COL32(18,18,28,255), IM_COL32(25,25,38,255), IM_COL32(25,25,38,255));
    DrawParticles(dl, io.DeltaTime);
    
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImVec2((float)g_width,(float)g_height));
    ImGui::Begin("##Panel", nullptr, ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground);
    
    // Header
    ImGui::SetCursorPos(ImVec2(20, 15));
    ImGui::SetWindowFontScale(1.2f);
    ImGui::TextColored(ImVec4(0.5f, 0.7f, 1.0f, 1.0f), "CLINE Admin Panel");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::SameLine(g_width - 180);
    ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.5f, 1.0f), "Toplam: %d Lisans", (int)g_licenses.size());
    
    // Yenile butonu
    ImGui::SameLine(g_width - 70);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.4f, 0.3f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.5f, 0.4f, 1));
    if (ImGui::Button("Yenile", ImVec2(55, 25))) { LoadLicenses(); }
    ImGui::PopStyleColor(2);
    
    dl->AddLine(ImVec2(15, 50), ImVec2(g_width-15, 50), IM_COL32(60,60,80,150), 1);
    
    // Sol Panel - Lisans Olustur
    float leftW = 280, leftX = 15, leftY = 60;
    dl->AddRectFilled(ImVec2(leftX, leftY), ImVec2(leftX+leftW, g_height-15), IM_COL32(22,22,35,220), 6);
    dl->AddRect(ImVec2(leftX, leftY), ImVec2(leftX+leftW, g_height-15), IM_COL32(50,50,70,150), 6);
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+15));
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Yeni Lisans Olustur");
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+45)); ImGui::PushItemWidth(leftW-30);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 8)); ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f,0.1f,0.15f,1));
    ImGui::InputTextWithHint("##newuser", "Kullanici Adi", g_newUsername, sizeof(g_newUsername));
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+85));
    ImGui::InputTextWithHint("##newpass", "Sifre (bos=otomatik)", g_newPassword, sizeof(g_newPassword));
    ImGui::PopStyleColor(); ImGui::PopStyleVar(2); ImGui::PopItemWidth();
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+125));
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.6f, 1.0f), "Sure:");
    const char* durations[] = {"7 Gun", "1 Ay", "3 Ay", "6 Ay", "1 Yil", "Lifetime"};
    int durValues[] = {7, 30, 90, 180, 365, -1};
    int durIdx = 1;
    for (int i = 0; i < 6; i++) if (durValues[i] == g_newDuration) durIdx = i;
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+145)); ImGui::PushItemWidth(leftW-30);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f,0.1f,0.15f,1));
    if (ImGui::BeginCombo("##duration", durations[durIdx])) {
        for (int i = 0; i < 6; i++) if (ImGui::Selectable(durations[i], durIdx == i)) g_newDuration = durValues[i];
        ImGui::EndCombo();
    }
    ImGui::PopStyleColor(); ImGui::PopItemWidth();
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+190));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.45f, 0.3f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.55f, 0.4f, 1));
    if (ImGui::Button("Lisans Olustur", ImVec2(leftW-30, 35))) {
        if (strlen(g_newUsername) > 0) {
            License lic;
            lic.username = g_newUsername;
            lic.password = strlen(g_newPassword) > 0 ? g_newPassword : GeneratePassword();
            lic.hwid = "";
            lic.daysLeft = g_newDuration;
            lic.banned = false;
            lic.hwidBanned = false;
            lic.createdAt = time(NULL);
            lic.firstLogin = 0;
            g_licenses.push_back(lic);
            SaveLicenses();
            
            // Kopyalanabilir format olustur ve panoya kopyala
            std::string copyFormat = "\"" + lic.username + ":" + lic.password + ":" + std::to_string(lic.daysLeft) + "\",";
            CopyToClipboard(copyFormat);
            
            memset(g_newUsername, 0, sizeof(g_newUsername));
            memset(g_newPassword, 0, sizeof(g_newPassword));
            Beep(800, 80);
        }
    }
    ImGui::PopStyleColor(2); ImGui::PopStyleVar();
    
    // Bilgi notu
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+230));
    ImGui::TextColored(ImVec4(0.4f, 0.6f, 0.4f, 0.8f), "Lisans kodu panoya");
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+245));
    ImGui::TextColored(ImVec4(0.4f, 0.6f, 0.4f, 0.8f), "kopyalandi!");

    // Sure Ekle bolumu
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+280));
    dl->AddLine(ImVec2(leftX+15, leftY+275), ImVec2(leftX+leftW-15, leftY+275), IM_COL32(50,50,70,150), 1);
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Secili Lisansa Sure Ekle");
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+310)); ImGui::PushItemWidth(leftW-30);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f,0.1f,0.15f,1));
    int addIdx = 1;
    for (int i = 0; i < 6; i++) if (durValues[i] == g_addDays) addIdx = i;
    if (ImGui::BeginCombo("##adddur", durations[addIdx])) {
        for (int i = 0; i < 6; i++) if (ImGui::Selectable(durations[i], addIdx == i)) g_addDays = durValues[i];
        ImGui::EndCombo();
    }
    ImGui::PopStyleColor(); ImGui::PopItemWidth();
    
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+350));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.4f, 0.5f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.5f, 0.6f, 1));
    if (ImGui::Button("Sure Ekle", ImVec2(leftW-30, 30))) {
        if (g_selectedLicense >= 0 && g_selectedLicense < (int)g_licenses.size()) {
            if (g_addDays == -1) g_licenses[g_selectedLicense].daysLeft = -1;
            else if (g_licenses[g_selectedLicense].daysLeft != -1) g_licenses[g_selectedLicense].daysLeft += g_addDays;
            SaveLicenses(); Beep(600, 60);
        }
    }
    ImGui::PopStyleColor(2);
    
    // Arama
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+410));
    dl->AddLine(ImVec2(leftX+15, leftY+405), ImVec2(leftX+leftW-15, leftY+405), IM_COL32(50,50,70,150), 1);
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Ara");
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+435)); ImGui::PushItemWidth(leftW-30);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f,0.1f,0.15f,1));
    ImGui::InputTextWithHint("##search", "Kullanici adi ara...", g_searchBuffer, sizeof(g_searchBuffer));
    ImGui::PopStyleColor(); ImGui::PopItemWidth();
    
    // Tum Lisanslari Kopyala butonu
    ImGui::SetCursorPos(ImVec2(leftX+15, leftY+480));
    dl->AddLine(ImVec2(leftX+15, leftY+475), ImVec2(leftX+leftW-15, leftY+475), IM_COL32(50,50,70,150), 1);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.4f, 0.3f, 0.5f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.5f, 0.4f, 0.6f, 1));
    if (ImGui::Button("Tum Kodlari Kopyala", ImVec2(leftW-30, 30))) {
        std::string allCodes = "";
        for (auto& lic : g_licenses) {
            allCodes += "    \"" + lic.username + ":" + lic.password + ":" + std::to_string(lic.daysLeft) + "\",\n";
        }
        CopyToClipboard(allCodes);
        Beep(1000, 60);
    }
    ImGui::PopStyleColor(2);
    
    // Sag Panel - Lisans Listesi
    float rightX = leftX + leftW + 15, rightW = g_width - rightX - 15;
    dl->AddRectFilled(ImVec2(rightX, leftY), ImVec2(rightX+rightW, g_height-15), IM_COL32(22,22,35,220), 6);
    dl->AddRect(ImVec2(rightX, leftY), ImVec2(rightX+rightW, g_height-15), IM_COL32(50,50,70,150), 6);
    
    ImGui::SetCursorPos(ImVec2(rightX+15, leftY+10));
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Lisans Listesi");
    
    // Tablo basliklari
    float colUser = rightX+15, colPass = rightX+130, colHwid = rightX+250, colTime = rightX+370, colStatus = rightX+510;
    ImGui::SetCursorPos(ImVec2(colUser, leftY+35)); ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "Kullanici");
    ImGui::SetCursorPos(ImVec2(colPass, leftY+35)); ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "Sifre");
    ImGui::SetCursorPos(ImVec2(colHwid, leftY+35)); ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "HWID");
    ImGui::SetCursorPos(ImVec2(colTime, leftY+35)); ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "Kalan Sure");
    ImGui::SetCursorPos(ImVec2(colStatus, leftY+35)); ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "Durum");
    dl->AddLine(ImVec2(rightX+10, leftY+55), ImVec2(rightX+rightW-10, leftY+55), IM_COL32(50,50,70,150), 1);

    // Lisans satirlari
    ImGui::SetCursorPos(ImVec2(rightX+5, leftY+60));
    ImGui::BeginChild("##liclist", ImVec2(rightW-10, g_height-leftY-85), false);
    
    std::string searchStr = g_searchBuffer;
    std::transform(searchStr.begin(), searchStr.end(), searchStr.begin(), ::tolower);
    
    for (int i = 0; i < (int)g_licenses.size(); i++) {
        auto& lic = g_licenses[i];
        std::string userLower = lic.username;
        std::transform(userLower.begin(), userLower.end(), userLower.begin(), ::tolower);
        if (!searchStr.empty() && userLower.find(searchStr) == std::string::npos) continue;
        
        bool selected = (g_selectedLicense == i);
        float rowY = ImGui::GetCursorPosY();
        
        ImVec4 rowColor = selected ? ImVec4(0.2f,0.3f,0.5f,0.5f) : ImVec4(0.15f,0.15f,0.2f,0.3f);
        if (lic.banned || lic.hwidBanned) rowColor = ImVec4(0.4f,0.15f,0.15f,0.4f);
        
        ImGui::PushStyleColor(ImGuiCol_Header, rowColor);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.25f,0.35f,0.55f,0.6f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.3f,0.4f,0.6f,0.7f));
        
        char label[128]; sprintf_s(label, "##lic%d", i);
        if (ImGui::Selectable(label, selected, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0, 22))) {
            g_selectedLicense = i;
        }
        ImGui::PopStyleColor(3);
        
        // Sag tik menu
        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Kopyala: Kullanici Adi")) CopyToClipboard(lic.username);
            if (ImGui::MenuItem("Kopyala: Sifre")) CopyToClipboard(lic.password);
            if (ImGui::MenuItem("Kopyala: HWID")) CopyToClipboard(lic.hwid);
            ImGui::Separator();
            if (ImGui::MenuItem(lic.banned ? "Ban Kaldir" : "Banla")) { lic.banned = !lic.banned; SaveLicenses(); }
            if (ImGui::MenuItem(lic.hwidBanned ? "HWID Ban Kaldir" : "HWID Banla")) { lic.hwidBanned = !lic.hwidBanned; SaveLicenses(); }
            if (ImGui::MenuItem("HWID Sifirla")) { lic.hwid = ""; lic.firstLogin = 0; SaveLicenses(); }
            ImGui::Separator();
            if (ImGui::MenuItem("Sil")) { g_licenses.erase(g_licenses.begin() + i); SaveLicenses(); g_selectedLicense = -1; }
            ImGui::EndPopup();
        }
        
        ImGui::SameLine(10); ImGui::TextColored(ImVec4(0.8f,0.8f,0.9f,1), "%s", lic.username.c_str());
        ImGui::SameLine(125); ImGui::TextColored(ImVec4(0.6f,0.6f,0.7f,1), "%s", lic.password.substr(0, 12).c_str());
        ImGui::SameLine(245); 
        if (lic.hwid.empty()) ImGui::TextColored(ImVec4(0.4f,0.4f,0.5f,1), "-");
        else ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "%s", lic.hwid.substr(0, 12).c_str());
        
        ImGui::SameLine(365);
        std::string remaining = GetRemainingStr(lic);
        ImVec4 timeColor = ImVec4(0.4f,0.9f,0.5f,1);
        if (remaining == "LIFETIME") timeColor = ImVec4(0.9f,0.8f,0.2f,1);
        else if (remaining == "SURESI DOLDU") timeColor = ImVec4(1.0f,0.3f,0.3f,1);
        else if (remaining.find("Bekliyor") != std::string::npos) timeColor = ImVec4(0.6f,0.6f,0.7f,1);
        ImGui::TextColored(timeColor, "%s", remaining.c_str());
        
        ImGui::SameLine(505);
        if (lic.banned) ImGui::TextColored(ImVec4(1,0.3f,0.3f,1), "BANLI");
        else if (lic.hwidBanned) ImGui::TextColored(ImVec4(1,0.5f,0.3f,1), "HWID BAN");
        else if (lic.firstLogin == 0) ImGui::TextColored(ImVec4(0.5f,0.5f,0.6f,1), "Bekliyor");
        else ImGui::TextColored(ImVec4(0.3f,0.9f,0.4f,1), "Aktif");
    }
    ImGui::EndChild();
    ImGui::End();
}

// ==================== DirectX ====================
bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd = {}; sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60; sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 }; D3D_FEATURE_LEVEL fl;
    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, levels, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &fl, &g_pd3dDeviceContext) != S_OK) return false;
    CreateRenderTarget(); return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBB;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBB));
    g_pd3dDevice->CreateRenderTargetView(pBB, NULL, &g_mainRenderTargetView);
    pBB->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_SIZE:
        if (g_pd3dDevice && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_DESTROY:
        g_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ==================== WinMain ====================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    ZeroMemory(&g_wc, sizeof(g_wc));
    g_wc.cbSize = sizeof(WNDCLASSEXW);
    g_wc.style = CS_CLASSDC;
    g_wc.lpfnWndProc = WndProc;
    g_wc.hInstance = GetModuleHandle(NULL);
    g_wc.lpszClassName = L"CLINEAdminPanel";
    RegisterClassExW(&g_wc);
    
    RECT desktop; GetWindowRect(GetDesktopWindow(), &desktop);
    g_hwnd = CreateWindowExW(0, L"CLINEAdminPanel", L"CLINE Admin Panel", WS_POPUP,
        (desktop.right - g_width) / 2, (desktop.bottom - g_height) / 2, g_width, g_height, NULL, NULL, g_wc.hInstance, NULL);
    
    if (!CreateDeviceD3D(g_hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(g_wc.lpszClassName, g_wc.hInstance);
        return 1;
    }
    
    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);
    
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0;
    style.FrameRounding = 4;
    style.GrabRounding = 4;
    style.ScrollbarRounding = 4;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.08f, 0.12f, 1);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.12f, 0.18f, 1);
    style.Colors[ImGuiCol_Button] = ImVec4(0.15f, 0.15f, 0.25f, 1);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.25f, 0.4f, 1);
    style.Colors[ImGuiCol_Header] = ImVec4(0.15f, 0.15f, 0.25f, 1);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.25f, 0.4f, 1);
    
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
    
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 16.0f);
    
    InitParticles();
    
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (g_running && msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }
        
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        
        switch (g_screen) {
            case 0: RenderLoginUI(); break;
            case 1: RenderPanelUI(); break;
        }
        
        ImGui::Render();
        const float cc[4] = {0.08f, 0.08f, 0.12f, 1};
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, cc);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);
    }
    
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(g_hwnd);
    UnregisterClassW(g_wc.lpszClassName, g_wc.hInstance);
    
    return 0;
}
