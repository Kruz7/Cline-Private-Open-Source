#pragma once
#include <algorithm>
#include <cmath>
#include <shlobj.h>
#include "Fonts.hpp"
#include "Logo.hpp"
#include "ClineLogo.hpp"
#include "PrewiewModel.hpp"

struct MenuStruct {
	ImVec2 Pos, Region, Spacing;
	ImVec2 WindowSize = { 900, 600 };
	ImFont* Inter;
	ImFont* InterSmaller;
	ImFont* InterSemiBold;
	ImFont* FontAwesome;
	ImFont* Arial;
	ImFont* Tahoma;
	ImFont* Verdana;
	ImFont* SegoeUI;
	ImFont* TimesNewRoman;
	ImFont* Calibri;
	ImFont* CourierNew;
	ImFont* Consolas;
	ImFont* TrebuchetMS;
	ImFontConfig Config;
	ID3D11ShaderResourceView* Logo;
	ID3D11ShaderResourceView* Chracter;
	DWORD ColorPickerFlags = ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoAlpha;
	int CurrentTab, SubTab1 = 0, SubTab2 = 0, SubTab3, SubTab4 = 0, SubTab5 = 0, SubTab6 = 0, SubTab7 = 0;
	float BackgroundRounding = 10.f, ChildRounding = 11.f, PageRounding = 4.f, ElementsRounding = 2.f;
	float ButtonHeight = 35.0f;
	float ButtonSpacing = 2.0f;
	float ButtonX = 15.0f;
	float SeparatorOffset = 3.0f;
	float InitialOffsetX = 0;
	int LastTab = -1;
	float TabAlpha = 0.0f;
	float MenuAlpha = 0.0f;
	const float AlphaSpeed = 0.02f;
	ImColor MainColor, BackgroundColor, HeaderColor, TabColor, SeparatorColor, ChildColor, ChildCapColor, ChildCapstructColor, PageActiveColor, PageActiveIconColor, PageColor, PageTextColor, ElementsColor, ElementsHoverColor, TextColor, TextActiveColor, TextHoverColor, AccentColor, CheckboxMarkColor;
} Menu;

// DEĞİŞTİRİLDİ: Sabit beyaz neon alt çizgi.
// 'extraPadding' ana sekmeler için daha geniş, alt sekmeler için 0 olacak.
static void DrawNeonGlowOnLastItem(bool isActive, float extraPadding = 0.0f) {
	if (!isActive) return;

	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 min = ImGui::GetItemRectMin();
	ImVec2 max = ImGui::GetItemRectMax();

	// 1. Çizgi Pozisyonu
	float y = max.y + 3.0f; // Öğenin 3px altı
	// 'extraPadding' ile genişliği ayarla
	float minX = min.x - extraPadding;
	float maxX = max.x + extraPadding;

	ImVec2 p1 = ImVec2(minX, y);
	ImVec2 p2 = ImVec2(maxX, y);

	// 2. Sabit Beyaz Neon Renk
	ImU32 col_outer = IM_COL32(255, 255, 255, 60);  // Dış parlama (en sönük)
	ImU32 col_mid = IM_COL32(255, 255, 255, 120); // Orta parlama
	ImU32 col_inner = IM_COL32(255, 255, 255, 200); // Çekirdek (en parlak)

	// 3. Neon Parlama (çok katmanlı)
	dl->AddLine(p1, p2, col_outer, 5.0f); // Dış
	dl->AddLine(p1, p2, col_mid, 3.0f);   // Orta
	dl->AddLine(p1, p2, col_inner, 1.5f); // Çekirdek
}


// Draw a subtle, non-animated underline for the active item with a small glow
// Restore previous subtle underline: non-animated, thin glow + inner bright line
// Animated slanted neon box for the active item: slides in/out and glows
static void DrawActiveUnderlineOnLastItem(bool isActive) {
	// Maintain animation state across frames
	static ImVec2 targetMin = ImVec2(0, 0), targetMax = ImVec2(0, 0);
	static ImVec2 animMin = ImVec2(0, 0), animMax = ImVec2(0, 0);
	static float progress = 0.0f; // 0 = hidden, 1 = shown
	static bool visible = false;

	ImDrawList* dl = ImGui::GetWindowDrawList();
	const float dt = ImGui::GetIO().DeltaTime;

	if (isActive) {
		targetMin = ImGui::GetItemRectMin();
		targetMax = ImGui::GetItemRectMax();
		visible = true;
	}
	else {
		// start hiding only if currently visible
		if (progress > 0.001f) visible = false;
	}

	// Smooth progress towards visible state
	const float speed = 8.0f; // higher = snappier

	if (progress <= 0.001f) return; // fully hidden

	// Interpolate animated rect (slide from below)
	ImVec2 slideOffset = ImVec2(0.0f, 8.0f);
	animMin = ImLerp(animMin, ImLerp(targetMin + slideOffset, targetMin, progress), 1.0f);
	animMax = ImLerp(animMax, ImLerp(targetMax + slideOffset, targetMax, progress), 1.0f);

	// Compute rotated rectangle (small slant)
	ImVec2 center = ImVec2((animMin.x + animMax.x) * 0.5f, (animMin.y + animMax.y) * 0.5f);
	float hx = (animMax.x - animMin.x) * 0.5f;
	float hy = (animMax.y - animMin.y) * 0.5f + 6.0f; // make box a bit taller than item
	float angle = -8.0f * (3.14159265f / 180.0f); // -8 degrees

	ImVec2 corners[4];
	corners[0] = ImVec2(-hx, -hy);
	corners[1] = ImVec2(hx, -hy);
	corners[2] = ImVec2(hx, hy);
	corners[3] = ImVec2(-hx, hy);

	for (int i = 0; i < 4; ++i) {
		float x = corners[i].x, y = corners[i].y;
		float rx = x * cosf(angle) - y * sinf(angle);
		float ry = x * sinf(angle) + y * cosf(angle);
		corners[i].x = center.x + rx;
		corners[i].y = center.y + ry + (animMax.y - targetMax.y) * 0.15f; // tiny vertical tweak
	}

	// Neon glow layers: outer soft fill, inner stroke, inner bright fill
	ImU32 glowCol = IM_COL32(255, 255, 255, (int)(60.0f * progress));
	ImU32 strokeCol = IM_COL32(255, 255, 255, (int)(160.0f * progress));
	ImU32 fillCol = IM_COL32(255, 255, 255, (int)(220.0f * progress));

	// Outer soft glow (filled polygon with low alpha and blur-like thickness)
	dl->AddConvexPolyFilled(corners, 4, IM_COL32(255, 255, 255, (int)(28.0f * progress)));
	// Stroke
	dl->AddPolyline(corners, 4, strokeCol, true, 2.2f + 1.5f * (1.0f - progress));
	// Inner bright fill slightly inset: compute inset polygon
	ImVec2 inset[4];
	for (int i = 0; i < 4; ++i) {
		ImVec2 a = corners[i];
		ImVec2 b = corners[(i + 1) & 3];
		ImVec2 dir = ImVec2(b.x - a.x, b.y - a.y);
		float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
		if (len > 0.0001f) dir = ImVec2(dir.x / len, dir.y / len);
		// inset amount scaled by progress
		float insetAmt = 4.0f * (1.0f - 0.35f * progress);
		inset[i] = ImVec2(a.x + dir.y * insetAmt, a.y - dir.x * insetAmt);
	}
	dl->AddConvexPolyFilled(inset, 4, fillCol);
}

// Animated floating particles background
static void DrawFloatingParticles(const ImVec2& pos, const ImVec2& size) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float t = ImGui::GetTime();
	
	// Particle system - yavaş hareket eden parçacıklar
	const int particleCount = 25;
	for (int i = 0; i < particleCount; ++i) {
		float seed = (float)i * 1.618f; // Golden ratio for distribution
		float baseX = fmodf(seed * 137.5f, size.x);
		float baseY = fmodf(seed * 89.3f, size.y);
		
		// Yavaş hareket
		float offsetX = sinf(t * 0.3f + seed) * 20.0f;
		float offsetY = cosf(t * 0.25f + seed * 0.7f) * 15.0f;
		
		ImVec2 particlePos = ImVec2(pos.x + baseX + offsetX, pos.y + baseY + offsetY);
		
		// Parçacık boyutu ve opaklık
		float sizeMod = 1.5f + sinf(t * 0.5f + seed) * 0.8f;
		int alpha = 30 + (int)(sinf(t * 0.4f + seed * 1.3f) * 20.0f);
		
		// Glow efekti
		dl->AddCircleFilled(particlePos, sizeMod * 3.0f, IM_COL32(255, 255, 255, alpha / 3), 12);
		dl->AddCircleFilled(particlePos, sizeMod * 1.5f, IM_COL32(255, 255, 255, alpha), 12);
	}
}

// Animated wave lines background
static void DrawWaveLines(const ImVec2& pos, const ImVec2& size) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float t = ImGui::GetTime();
	
	const int waveCount = 4;
	float waveSpacing = size.y / (waveCount + 1);
	
	for (int w = 0; w < waveCount; ++w) {
		float baseY = pos.y + waveSpacing * (w + 1);
		float amplitude = 8.0f + w * 3.0f;
		float frequency = 0.015f + w * 0.003f;
		float speed = 0.5f + w * 0.15f;
		float phase = t * speed + w * 1.5f;
		
		// Glow layer
		ImVec2 prevGlow = ImVec2(pos.x, baseY + sinf(pos.x * frequency + phase) * amplitude);
		for (float x = pos.x + 8.0f; x <= pos.x + size.x; x += 8.0f) {
			float y = baseY + sinf(x * frequency + phase) * amplitude;
			dl->AddLine(prevGlow, ImVec2(x, y), IM_COL32(255, 255, 255, 15), 4.0f);
			prevGlow = ImVec2(x, y);
		}
		
		// Main line
		ImVec2 prev = ImVec2(pos.x, baseY + sinf(pos.x * frequency + phase) * amplitude);
		for (float x = pos.x + 8.0f; x <= pos.x + size.x; x += 8.0f) {
			float y = baseY + sinf(x * frequency + phase) * amplitude;
			dl->AddLine(prev, ImVec2(x, y), IM_COL32(255, 255, 255, 35 + w * 5), 1.5f);
			prev = ImVec2(x, y);
		}
	}
}

// Animated grid pulse effect
static void DrawPulsingGrid(const ImVec2& pos, const ImVec2& size) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float t = ImGui::GetTime();
	
	float gridSize = 50.0f;
	int cols = (int)(size.x / gridSize) + 1;
	int rows = (int)(size.y / gridSize) + 1;
	
	for (int r = 0; r < rows; ++r) {
		for (int c = 0; c < cols; ++c) {
			ImVec2 gridPos = ImVec2(pos.x + c * gridSize, pos.y + r * gridSize);
			
			// Pulse efekti - merkeze uzaklığa göre
			float distFromCenter = sqrtf(
				powf((gridPos.x - pos.x - size.x * 0.5f) / size.x, 2) +
				powf((gridPos.y - pos.y - size.y * 0.5f) / size.y, 2)
			);
			
			float pulse = sinf(t * 1.5f - distFromCenter * 3.0f);
			int alpha = (int)(15.0f + pulse * 10.0f);
			if (alpha < 5) alpha = 5;
			
			// Grid noktası
			dl->AddCircleFilled(gridPos, 1.5f + pulse * 0.5f, IM_COL32(255, 255, 255, alpha), 8);
		}
	}
}

// Animated aurora/gradient effect
static void DrawAuroraEffect(const ImVec2& pos, const ImVec2& size) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float t = ImGui::GetTime();
	
	// Gradient bands that slowly shift
	const int bandCount = 3;
	for (int b = 0; b < bandCount; ++b) {
		float bandY = pos.y + size.y * (0.3f + b * 0.2f);
		float bandHeight = size.y * 0.15f;
		float offset = sinf(t * 0.3f + b * 2.0f) * 30.0f;
		
		// Gradient alpha based on position
		for (float y = bandY + offset; y < bandY + bandHeight + offset && y < pos.y + size.y; y += 5.0f) {
			if (y < pos.y) continue;
			
			float progress = (y - bandY - offset) / bandHeight;
			int alpha = (int)(20.0f * sinf(progress * 3.14159f));
			
			dl->AddLine(
				ImVec2(pos.x, y),
				ImVec2(pos.x + size.x, y),
				IM_COL32(255, 255, 255, alpha),
				1.0f
			);
		}
	}
}

// Draw animated topography-like subtle neon lines across the whole menu background
static void DrawTopographyBackground(const ImVec2& pos, const ImVec2& size) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float t = ImGui::GetTime(); // Animasyon için zaman
	
	int rows = 6;
	float bandH = size.y * 0.22f;
	float centerY = pos.y + size.y * 0.5f - bandH * 0.5f;
	float left = pos.x;
	float right = pos.x + size.x;
	float freq = 0.0095f;
	float step = 12.0f;

	ImU32 verySoft = IM_COL32(255, 255, 255, 16);
	ImU32 soft = IM_COL32(255, 255, 255, 34);
	ImU32 core = IM_COL32(255, 255, 255, 88);

	for (int r = 0; r < rows; ++r) {
		float v = (float)r / (float)(rows - 1);
		float yBase = centerY + v * bandH;
		float amp = 4.0f + v * 3.0f;
		// Animasyonlu phase
		float phase = t * 0.3f + r * 0.6f;

		float prevX = left;
		float prevY = yBase + sinf(prevX * freq + phase) * amp;
		for (float x = left + step; x <= right + 0.1f; x += step) {
			float y = yBase + sinf(x * freq + phase) * amp;
			dl->AddLine(ImVec2(prevX, prevY), ImVec2(x, y), verySoft, 5.0f);
			prevX = x; prevY = y;
		}

		prevX = left;
		prevY = yBase + sinf(prevX * freq + phase) * amp;
		for (float x = left + step; x <= right + 0.1f; x += step) {
			float y = yBase + sinf(x * freq + phase) * amp;
			dl->AddLine(ImVec2(prevX, prevY), ImVec2(x, y), soft, 3.0f);
			prevX = x; prevY = y;
		}

		prevX = left;
		prevY = yBase + sinf(prevX * freq + phase) * amp;
		for (float x = left + step; x <= right + 0.1f; x += step) {
			float y = yBase + sinf(x * freq + phase) * amp;
			dl->AddLine(ImVec2(prevX, prevY), ImVec2(x, y), core, 1.8f);
			prevX = x; prevY = y;
		}
	}
}

void InitializeMenu(ID3D11Device* pDevice) {
	D3DX11_IMAGE_LOAD_INFO info;
	ID3DX11ThreadPump* pump{ nullptr };

	D3DX11CreateShaderResourceViewFromMemory(pDevice, ClineLogo, sizeof(ClineLogo), &info, pump, &Menu.Logo, 0);
	// PrewiewModel.hpp'deki karakter resmini kullan
	D3DX11CreateShaderResourceViewFromMemory(pDevice, Chracter, sizeof(Chracter), &info, pump, &Menu.Chracter, 0);

	auto& io = ImGui::GetIO();
	auto& style = ImGui::GetStyle();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;

	static const ImWchar iconsRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
	ImFontConfig iconsConfig;
	iconsConfig.MergeMode = true;
	iconsConfig.PixelSnapH = true;
	iconsConfig.OversampleH = 3;
	iconsConfig.OversampleV = 3;

	// Modern ve güzel fontlar - Segoe UI Bold ana font olarak
	// Ana menü fontu - Segoe UI Bold modern ve kalın görünüm
	Menu.Inter = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\segoeuib.ttf"), 17.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
	if (!Menu.Inter) {
		Menu.Inter = io.Fonts->AddFontFromMemoryTTF(Inter, sizeof(Inter), 17.0f, &Menu.Config, io.Fonts->GetGlyphRangesCyrillic());
	}
	Menu.InterSmaller = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\segoeuib.ttf"), 13.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
	if (!Menu.InterSmaller) {
		Menu.InterSmaller = io.Fonts->AddFontFromMemoryTTF(Inter, sizeof(Inter), 13.0f, &Menu.Config, io.Fonts->GetGlyphRangesCyrillic());
	}
	Menu.FontAwesome = io.Fonts->AddFontFromMemoryCompressedTTF(FontAwesomeData, FontAwesomeDataSize, 17.f, &iconsConfig, iconsRanges);
	
	// ESP için özel font - Segoe UI Bold daha temiz ve modern görünüm sağlar
	Menu.InterSemiBold = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\segoeuib.ttf"), 16.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
	if (!Menu.InterSemiBold) {
		// Fallback: Segoe UI yoksa Tahoma kullan
		Menu.InterSemiBold = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\tahomabd.ttf"), 15.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
	}
	if (!Menu.InterSemiBold) {
		// Son çare: Inter kullan
		Menu.InterSemiBold = io.Fonts->AddFontFromMemoryTTF(Inter, sizeof(Inter), 16.0f, &Menu.Config, io.Fonts->GetGlyphRangesCyrillic());
	}
	
	// Alternatif fontlar - farklı boyutlarda
	Menu.Arial = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\arial.ttf"), 14.0f);
	Menu.Tahoma = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\tahoma.ttf"), 14.0f);
	Menu.Verdana = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\verdana.ttf"), 14.0f);
	Menu.SegoeUI = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\segoeui.ttf"), 15.0f);
	Menu.TimesNewRoman = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\times.ttf"), 15.0f);
	Menu.Calibri = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\calibri.ttf"), 15.0f);
	Menu.CourierNew = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\cour.ttf"), 14.0f);
	Menu.Consolas = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\consola.ttf"), 14.0f);
	Menu.TrebuchetMS = io.Fonts->AddFontFromFileTTF(XorString("C:\\Windows\\Fonts\\trebuc.ttf"), 14.0f);

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ResizeGrip, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ResizeGripActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ResizeGripActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

	style.WindowPadding = ImVec2(0, 0);
	style.ItemSpacing = ImVec2(20, 20);
	style.WindowBorderSize = 0;
	style.ScrollbarSize = 1.f;

	Menu.MainColor = ImColor(255, 255, 255);
	// Şeffaf renkler - modern glassmorphism efekti
	Menu.BackgroundColor = ImColor(12, 12, 15, 200);  // Daha şeffaf arka plan
	Menu.HeaderColor = ImColor(15, 15, 18, 180);      // Şeffaf header
	Menu.TabColor = ImColor(20, 20, 24, 160);         // Şeffaf tab
	Menu.AccentColor = ImColor(45, 45, 55, 180);      // Şeffaf accent
	Menu.ElementsHoverColor = ImColor(35, 35, 45, 200); // Hover efekti
	Menu.CheckboxMarkColor = ImColor(255, 255, 255);
	Menu.ChildColor = ImColor(22, 22, 28, 170);       // Şeffaf child
	Menu.ChildCapColor = ImColor(22, 22, 28, 170);
	Menu.ChildCapstructColor = ImColor(22, 22, 28, 170);
	Menu.PageTextColor = ImColor(255, 255, 255, 240);
	Menu.PageActiveColor = ImColor(30, 30, 38, 190);  // Aktif sayfa
	Menu.PageActiveIconColor = ImColor(255, 255, 255);
	Menu.PageColor = ImColor(24, 24, 30, 160);        // Şeffaf sayfa
	Menu.TextActiveColor = ImColor(255, 255, 255, 255);
	Menu.TextHoverColor = ImColor(255, 255, 255, 240);
	Menu.TextColor = ImColor(255, 255, 255, 220);     // Biraz daha yumuşak text
	Menu.SeparatorColor = ImColor(60, 60, 75, 150);   // Şeffaf separator
}

#include "Items.hpp"
namespace Cheats {
	namespace MenuUtils {
		int MenuKey = VK_INSERT;
		const char* Fonts[] = { "Segoe UI Bold", "Arial", "Tahoma", "Verdana", "Segoe UI", "Times New Roman", "Calibri", "Courier New", "Consolas", "Trebuchet MS" };
		int SelectedFontIndex = 0;
		bool StreamProof = false;
	}

	namespace AimAssist {
		bool OnlyVisible = false;
		bool IgnorePed = true;
		bool IgnoreDeath = true;
		static int SelectedMode = 0;
		const char* ModesAimAssist[] = { "Aimbot", "Silent", "T.Bot" };

		namespace Aimbot {
			bool Enabled = false;
			bool DrawFov = false;
			ImColor Color = ImColor(255, 255, 255);
			// ESP skeleton koordinatlarıyla uyumlu bone listesi
			const char* Type[9] = { "Head", "Neck", "Chest", "RightHand", "LeftHand", "RightAnkle", "LeftAnkle", "RightFoot", "LeftFoot" };

			int SelectedType = 0;
			int Key;
			int Fov = 50;
			int Smooth = 5;
			int Distance = 300;
		}

		namespace Silent {
			bool Enabled = false;
			bool RandomTarget = false;
			bool DrawFov = false;
			ImColor Color = ImColor(255, 255, 255);
			// ESP skeleton koordinatlarıyla uyumlu bone listesi
			const char* Type[9] = { "Head", "Neck", "Chest", "RightHand", "LeftHand", "RightAnkle", "LeftAnkle", "RightFoot", "LeftFoot" };

			int SelectedType = 0;
			bool Pslient = false;
			int Key;
			int Fov = 50;
			int Smooth = 5;
			int Distance = 300;
			int MissChance = 0; // 0-100 yüzde
		}

		namespace Triggerbot {
			bool Enabled = false;
			bool DrawFov = false;
			ImColor Color = ImColor(255, 255, 255);
			// ESP skeleton koordinatlarıyla uyumlu bone listesi
			const char* Type[9] = { "Head", "Neck", "Chest", "RightHand", "LeftHand", "RightAnkle", "LeftAnkle", "RightFoot", "LeftFoot" };

			int SelectedType = 0;
			int Key;
			int Fov = 50;
			int Smooth = 5;
			int Delay = 1;
			int CrosshairTolerance = 5;
			int Distance = 300;
		}
	}

	namespace Players {
		bool OnlyVisible = false;
		bool IgnorePed = true;
		bool IgnoreDeath = true;
		int Distance = 300;

		namespace DrawSkeleton {
			bool Enabled = false;
			ImColor Color = ImColor(255, 255, 255);
			ImColor NotVisibleColor = ImColor(255, 100, 100); // Görünmeyenler için kırmızımsı
		}

		namespace DrawId {
			bool Enabled = false;
			ImColor Color = ImColor(255, 255, 255);
			ImColor NotVisibleColor = ImColor(150, 150, 150); // Görünmeyenler için gri
		}

		namespace DrawName {
			bool Enabled = false;
			ImColor Color = ImColor(255, 255, 255);
			ImColor NotVisibleColor = ImColor(150, 150, 150); // Görünmeyenler için gri
		}

		namespace DrawBox {
			bool Enabled = false;
			const char* Type[2]{ "2D", "Corner" };
			int SelectedType = 0;
			ImColor Color = ImColor(255, 255, 255);
			float Size = 0.75f;
			bool UseCustomGradient = false;
			ImColor BoxGradientTopColor = ImColor(0, 0, 255, 255);
			ImColor BoxGradientBottomColor = ImColor(255, 0, 0, 255);
			bool GradientEnabled = false;
			float GradientIntensity = 0.0f;
		}

		namespace DrawLine {
			bool Enabled = false;
			const char* Type[3]{ "Top", "Center", "Bottom" };
			int SelectedType = 0;
			ImColor Color = ImColor(255, 255, 255);
		}

		namespace DrawDistance {
			bool Enabled = false;
			bool StyleBg = false;
			ImColor Color = ImColor(255, 255, 255);
		}

		namespace DrawHealth {
			bool Enabled = false;
		}

		namespace DrawArmor {
			bool Enabled = false;
		}

		namespace DrawWeaponName {
			bool Enabled = false;
			ImColor Color = ImColor(255, 255, 255);
		}
	}

	namespace Vehicle {
		ImColor HealthBarColor = ImColor(0, 255, 0, 255);
		ImColor DistanceColor = ImColor(255, 255, 255, 255);
		ImColor SnaplineColor = ImColor(255, 255, 255, 255);
		ImColor MarkerOuterColor = ImColor(0, 0, 0, 100);
		ImColor MarkerInnerColor = ImColor(255, 0, 0, 255);

		bool Enabled = false;
		bool DrawLocalVehicle = false;
		bool DrawEnemyVehicle = false;
		bool VehicleHealth = false;
		bool VehicleEspShowDistance = false;
		bool VehicleEspSnapline = false;
		bool VehicleMarker = false;
		int Distance = 300;
		bool Fix;
		int FixKey;
	}

	namespace Crosshairs {
		bool Enabled = false;
		int SelectedType = 0;
		const char* Type[10]{ "Type 1", "Type 2", "Type 3", "Type 4", "Type 5", "Type 6", "Type 7", "Type 8", "Type 9", "Type 10" };
		int Size = 10;
		ImColor Color = ImColor(255, 255, 255);
	}



	namespace Exploit {
		bool HealthBoost = false;
		float HealthBoostValue = 200.0f;
		int HealthBoostKey;

		bool ArmorBoost = false;
		float ArmorBoostValue = 20.0f;
		int ArmorBoostKey;

		bool InfiniteAmmo = false;
		bool NoRecoil = false;
		bool NoSpread = false;
		bool NoReload = false;
		bool NoRange = false;
		bool ReloadAmmo = false;
		int ReloadValue = 1;
		int ReloadAmmoKey;
	}

	namespace NoClip {
		bool Enabled = false;
		int Speed;
		int Key;
	}

	namespace Teleport {
		bool TeleportWaypoint = false;
		bool CustomTeleportWaypoint = false;
		float posX = 0.0f, posY = 0.0f;
	}
}

static int SelectedItemVehicle = -1;
static char SearchBufferVehicle[128] = "";
std::vector<std::string> VehicleNames = {};

static std::vector<int> playerIDs;
static std::map<int, bool> friendStatus;
static std::vector<int> newPlayerIDs;
static std::vector<int> oldPlayerIDs = playerIDs;
static std::vector<std::string> playerNames;

static int selectedPlayerID = -1;
static int selectedItemPlayer = -1;
static char searchBuffer[128] = "";
static bool Teleport = false;

void SelectTarget(int& selectedType) {
	if (!Menu.Chracter) {
		return;
	}

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 childPos = ImGui::GetCursorScreenPos();
	ImVec2 windowSize = ImGui::GetContentRegionAvail();
	ImVec2 imageSize = ImVec2(200, 380);

	// Ortalama
	float imagePosX = childPos.x + (windowSize.x - imageSize.x) * 0.5f;
	float imagePosY = childPos.y + 15.0f;
	ImVec2 imagePos = ImVec2(imagePosX, imagePosY);

	// Karakter resmi
	drawList->AddImage((ImTextureID)Menu.Chracter, imagePos, ImVec2(imagePos.x + imageSize.x, imagePos.y + imageSize.y));

	// Bone pozisyonları - fotoğraftaki karaktere göre ayarlandı
	float cx = imagePos.x + imageSize.x * 0.5f;
	float headY = imagePos.y + imageSize.y * 0.08f;
	float neckY = imagePos.y + imageSize.y * 0.16f;
	float chestY = imagePos.y + imageSize.y * 0.32f;
	float handY = imagePos.y + imageSize.y * 0.48f;
	float ankleY = imagePos.y + imageSize.y * 0.78f;
	float footY = imagePos.y + imageSize.y * 0.92f;
	
	// Offset'ler - karakter resminin sınırları içinde kalacak şekilde ayarlandı
	float armOffset = imageSize.x * 0.30f;  // Biraz daha içe çekildi
	float legOffset = imageSize.x * 0.16f;  // Biraz daha içe çekildi
	float checkboxRadius = 7.5f;
	
	ImU32 lineColor = IM_COL32(255, 255, 255, 160);
	float lineThickness = 1.5f;
	
	bool selectedParts[9] = { false };
	if (selectedType >= 0 && selectedType < 9) {
		selectedParts[selectedType] = true;
	}

	// Noktalı çizgi çizim fonksiyonu
	auto DrawDottedLine = [&](ImVec2 start, ImVec2 end) {
		float dist = sqrtf((end.x - start.x) * (end.x - start.x) + (end.y - start.y) * (end.y - start.y));
		int dots = (int)(dist / 5.0f);
		for (int i = 0; i < dots; i++) {
			float t = (float)i / (float)dots;
			ImVec2 pos = ImVec2(start.x + (end.x - start.x) * t, start.y + (end.y - start.y) * t);
			drawList->AddCircleFilled(pos, 1.5f, lineColor);
		}
	};

	// Label çizim fonksiyonu - küçük font ile fotoğraftaki gibi
	auto DrawLabel = [&](const char* text, ImVec2 checkPos, bool isLeft, bool isSelected) {
		// Küçük font kullan
		ImGui::PushFont(Menu.InterSmaller);
		ImVec2 textSize = ImGui::CalcTextSize(text);
		
		// Çizgi uzunluğunu optimize et - daha kısa
		float lineLen = isLeft ? 55.0f : 55.0f;
		
		ImVec2 lineEnd = isLeft ? ImVec2(checkPos.x - lineLen, checkPos.y) : ImVec2(checkPos.x + lineLen, checkPos.y);
		
		// Noktalı çizgi
		DrawDottedLine(checkPos, lineEnd);
		
		// Label pozisyonu - window sınırlarını kontrol et
		ImVec2 labelPos;
		if (isLeft) {
			labelPos = ImVec2(lineEnd.x - textSize.x - 4.0f, lineEnd.y - textSize.y * 0.5f);
			// Sol sınır kontrolü
			if (labelPos.x < childPos.x + 5.0f) {
				labelPos.x = childPos.x + 5.0f;
			}
		} else {
			labelPos = ImVec2(lineEnd.x + 4.0f, lineEnd.y - textSize.y * 0.5f);
			// Sağ sınır kontrolü
			if (labelPos.x + textSize.x > childPos.x + windowSize.x - 5.0f) {
				labelPos.x = childPos.x + windowSize.x - textSize.x - 5.0f;
			}
		}
		
		// Seçili ise arka plan kutusu - daha küçük padding
		if (isSelected) {
			ImVec2 bgMin = ImVec2(labelPos.x - 3.0f, labelPos.y - 2.0f);
			ImVec2 bgMax = ImVec2(labelPos.x + textSize.x + 3.0f, labelPos.y + textSize.y + 2.0f);
			drawList->AddRectFilled(bgMin, bgMax, IM_COL32(70, 70, 70, 240), 3.0f);
			drawList->AddRect(bgMin, bgMax, IM_COL32(255, 255, 255, 200), 3.0f);
		}
		
		// Label text - küçük font ile
		drawList->AddText(Menu.InterSmaller, Menu.InterSmaller->FontSize, labelPos, IM_COL32(255, 255, 255, 255), text);
		ImGui::PopFont();
	};

	// Head - sağda
	ImVec2 headPos = ImVec2(cx, headY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("Head"), &selectedParts[0], headPos, checkboxRadius)) {
		selectedType = 0;
	}
	DrawLabel("Head", headPos, false, selectedParts[0]);

	// Neck - solda
	ImVec2 neckPos = ImVec2(cx, neckY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("Neck"), &selectedParts[1], neckPos, checkboxRadius)) {
		selectedType = 1;
	}
	DrawLabel("Neck", neckPos, true, selectedParts[1]);

	// Chest - sağda
	ImVec2 chestPos = ImVec2(cx, chestY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("Chest"), &selectedParts[2], chestPos, checkboxRadius)) {
		selectedType = 2;
	}
	DrawLabel("Chest", chestPos, false, selectedParts[2]);

	// L.Hand - solda
	ImVec2 lHandPos = ImVec2(cx - armOffset, handY);
	// Checkbox'ı önce çiz, sonra label'ı çiz (checkbox pozisyonu referans alınacak)
	if (CustomImGui::RoundAwesomeCheckbox(XorString("L.Hand"), &selectedParts[4], lHandPos, checkboxRadius)) {
		selectedType = 4;
	}
	DrawLabel("L.Hand", lHandPos, true, selectedParts[4]);

	// R.Hand - sağda
	ImVec2 rHandPos = ImVec2(cx + armOffset, handY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("R.Hand"), &selectedParts[3], rHandPos, checkboxRadius)) {
		selectedType = 3;
	}
	DrawLabel("R.Hand", rHandPos, false, selectedParts[3]);

	// L.Ankle - solda
	ImVec2 lAnklePos = ImVec2(cx - legOffset, ankleY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("L.Ankle"), &selectedParts[6], lAnklePos, checkboxRadius)) {
		selectedType = 6;
	}
	DrawLabel("L.Ankle", lAnklePos, true, selectedParts[6]);

	// R.Ankle - sağda
	ImVec2 rAnklePos = ImVec2(cx + legOffset, ankleY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("R.Ankle"), &selectedParts[5], rAnklePos, checkboxRadius)) {
		selectedType = 5;
	}
	DrawLabel("R.Ankle", rAnklePos, false, selectedParts[5]);

	// L.Foot - solda
	ImVec2 lFootPos = ImVec2(cx - legOffset, footY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("L.Foot"), &selectedParts[8], lFootPos, checkboxRadius)) {
		selectedType = 8;
	}
	DrawLabel("L.Foot", lFootPos, true, selectedParts[8]);

	// R.Foot - sağda
	ImVec2 rFootPos = ImVec2(cx + legOffset, footY);
	if (CustomImGui::RoundAwesomeCheckbox(XorString("R.Foot"), &selectedParts[7], rFootPos, checkboxRadius)) {
		selectedType = 7;
	}
	DrawLabel("R.Foot", rFootPos, false, selectedParts[7]);
}

// Preview için sürüklenebilir element offsetleri - ESP'de de kullanılıyor
namespace Cheats {
	namespace ESPOffsets {
		ImVec2 NameOffset = ImVec2(0, -22);
		ImVec2 HealthOffset = ImVec2(0, 5);
		ImVec2 ArmorOffset = ImVec2(-10, 0);
		ImVec2 WeaponOffset = ImVec2(0, 0);
		ImVec2 DistanceOffset = ImVec2(0, 0);
		
		// Default değerler (reset için)
		static const ImVec2 DefaultNameOffset = ImVec2(0, -22);
		static const ImVec2 DefaultHealthOffset = ImVec2(0, 5);
		static const ImVec2 DefaultArmorOffset = ImVec2(-10, 0);
		static const ImVec2 DefaultWeaponOffset = ImVec2(0, 0);
		static const ImVec2 DefaultDistanceOffset = ImVec2(0, 0);
		
		// Reset fonksiyonu
		static void ResetToDefaults() {
			NameOffset = DefaultNameOffset;
			HealthOffset = DefaultHealthOffset;
			ArmorOffset = DefaultArmorOffset;
			WeaponOffset = DefaultWeaponOffset;
			DistanceOffset = DefaultDistanceOffset;
		}
	}
}
static int draggingElement = -1;

void DrawPreview() {
	if (!Menu.Chracter) return;
	ImGui::PushFont(Menu.InterSemiBold);

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 childPos = ImGui::GetCursorScreenPos();
	ImVec2 windowSize = ImGui::GetContentRegionAvail();
	ImVec2 imageSize = ImVec2(200, 380);

	// Ortalama
	float imagePosX = childPos.x + (windowSize.x - imageSize.x) * 0.5f;
	float imagePosY = childPos.y + 15.0f;
	ImVec2 imagePos = ImVec2(imagePosX, imagePosY);

	// Karakter arka planda
	drawList->AddImage((ImTextureID)Menu.Chracter, imagePos, ImVec2(imagePos.x + imageSize.x, imagePos.y + imageSize.y));
	
	// Skeleton
	if (Cheats::Players::DrawSkeleton::Enabled) {
		float cx = imagePos.x + imageSize.x * 0.5f;
		float headY = imagePos.y + imageSize.y * 0.08f;
		float neckY = imagePos.y + imageSize.y * 0.16f;
		float shoulderY = imagePos.y + imageSize.y * 0.20f;
		float elbowY = imagePos.y + imageSize.y * 0.35f;
		float handY = imagePos.y + imageSize.y * 0.48f;
		float spineY = imagePos.y + imageSize.y * 0.35f;
		float hipY = imagePos.y + imageSize.y * 0.48f;
		float kneeY = imagePos.y + imageSize.y * 0.68f;
		float footY = imagePos.y + imageSize.y * 0.92f;
		
		float shoulderW = imageSize.x * 0.22f;
		float hipW = imageSize.x * 0.10f;
		float elbowW = imageSize.x * 0.28f;
		float handW = imageSize.x * 0.35f;
		float kneeW = imageSize.x * 0.15f;
		float footW = imageSize.x * 0.18f;

		ImU32 skeletonColor = Cheats::Players::DrawSkeleton::Color;
		float thickness = 2.0f;
		ImU32 glowColor = IM_COL32(
			(int)(Cheats::Players::DrawSkeleton::Color.Value.x * 255),
			(int)(Cheats::Players::DrawSkeleton::Color.Value.y * 255),
			(int)(Cheats::Players::DrawSkeleton::Color.Value.z * 255), 60);
		
		auto DrawSkeletonLine = [&](ImVec2 a, ImVec2 b) {
			drawList->AddLine(a, b, glowColor, thickness + 2.0f);
			drawList->AddLine(a, b, skeletonColor, thickness);
		};

		DrawSkeletonLine(ImVec2(cx, headY), ImVec2(cx, neckY));
		DrawSkeletonLine(ImVec2(cx, neckY), ImVec2(cx - shoulderW, shoulderY));
		DrawSkeletonLine(ImVec2(cx, neckY), ImVec2(cx + shoulderW, shoulderY));
		DrawSkeletonLine(ImVec2(cx - shoulderW, shoulderY), ImVec2(cx - elbowW, elbowY));
		DrawSkeletonLine(ImVec2(cx + shoulderW, shoulderY), ImVec2(cx + elbowW, elbowY));
		DrawSkeletonLine(ImVec2(cx - elbowW, elbowY), ImVec2(cx - handW, handY));
		DrawSkeletonLine(ImVec2(cx + elbowW, elbowY), ImVec2(cx + handW, handY));
		DrawSkeletonLine(ImVec2(cx, neckY), ImVec2(cx, spineY));
		DrawSkeletonLine(ImVec2(cx, spineY), ImVec2(cx - hipW, hipY));
		DrawSkeletonLine(ImVec2(cx, spineY), ImVec2(cx + hipW, hipY));
		DrawSkeletonLine(ImVec2(cx - hipW, hipY), ImVec2(cx - kneeW, kneeY));
		DrawSkeletonLine(ImVec2(cx + hipW, hipY), ImVec2(cx + kneeW, kneeY));
		DrawSkeletonLine(ImVec2(cx - kneeW, kneeY), ImVec2(cx - footW, footY));
		DrawSkeletonLine(ImVec2(cx + kneeW, kneeY), ImVec2(cx + footW, footY));
		
		drawList->AddCircleFilled(ImVec2(cx, headY), 3.5f, skeletonColor);
		drawList->AddCircleFilled(ImVec2(cx, neckY), 3.0f, skeletonColor);
	}

	// Box
	if (Cheats::Players::DrawBox::Enabled) {
		if (Cheats::Players::DrawBox::SelectedType == 0) {
			ImVec2 boxTL = imagePos;
			ImVec2 boxBR = ImVec2(imagePos.x + imageSize.x, imagePos.y + imageSize.y);
			drawList->AddRect(boxTL, boxBR, IM_COL32(0, 0, 0, 200), 0, 0, 2.5f);
			drawList->AddRect(boxTL, boxBR, Cheats::Players::DrawBox::Color, 0, 0, 1.5f);
		}
		else if (Cheats::Players::DrawBox::SelectedType == 1) {
			float cornerSize = 15.0f;
			ImVec2 boxTL = imagePos;
			ImVec2 boxBR = ImVec2(imagePos.x + imageSize.x, imagePos.y + imageSize.y);
			ImVec2 boxTR = ImVec2(boxBR.x, boxTL.y);
			ImVec2 boxBL = ImVec2(boxTL.x, boxBR.y);
			ImU32 outlineCol = IM_COL32(0, 0, 0, 200);
			
			// Outline
			drawList->AddLine(boxTL, ImVec2(boxTL.x + cornerSize, boxTL.y), outlineCol, 4.0f);
			drawList->AddLine(boxTL, ImVec2(boxTL.x, boxTL.y + cornerSize), outlineCol, 4.0f);
			drawList->AddLine(boxTR, ImVec2(boxTR.x - cornerSize, boxTR.y), outlineCol, 4.0f);
			drawList->AddLine(boxTR, ImVec2(boxTR.x, boxTR.y + cornerSize), outlineCol, 4.0f);
			drawList->AddLine(boxBL, ImVec2(boxBL.x + cornerSize, boxBL.y), outlineCol, 4.0f);
			drawList->AddLine(boxBL, ImVec2(boxBL.x, boxBL.y - cornerSize), outlineCol, 4.0f);
			drawList->AddLine(boxBR, ImVec2(boxBR.x - cornerSize, boxBR.y), outlineCol, 4.0f);
			drawList->AddLine(boxBR, ImVec2(boxBR.x, boxBR.y - cornerSize), outlineCol, 4.0f);
			
			// Main color
			drawList->AddLine(boxTL, ImVec2(boxTL.x + cornerSize, boxTL.y), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxTL, ImVec2(boxTL.x, boxTL.y + cornerSize), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxTR, ImVec2(boxTR.x - cornerSize, boxTR.y), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxTR, ImVec2(boxTR.x, boxTR.y + cornerSize), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxBL, ImVec2(boxBL.x + cornerSize, boxBL.y), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxBL, ImVec2(boxBL.x, boxBL.y - cornerSize), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxBR, ImVec2(boxBR.x - cornerSize, boxBR.y), Cheats::Players::DrawBox::Color, 2.5f);
			drawList->AddLine(boxBR, ImVec2(boxBR.x, boxBR.y - cornerSize), Cheats::Players::DrawBox::Color, 2.5f);
		}
	}

	// Mouse sürükleme kontrolü
	ImVec2 mousePos = ImGui::GetMousePos();
	bool rightMouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Right);
	
	// Armor Bar - MAVİ gradient, sürüklenebilir
	if (Cheats::Players::DrawArmor::Enabled) {
		float barHeight = imageSize.y;
		float barWidth = 6.0f;
		ImVec2 barTL = ImVec2(imagePos.x + Cheats::ESPOffsets::ArmorOffset.x - barWidth, imagePos.y + Cheats::ESPOffsets::ArmorOffset.y);
		ImVec2 barBR = ImVec2(barTL.x + barWidth, barTL.y + barHeight);
		
		ImRect armorRect(barTL, barBR);
		if (rightMouseDown && armorRect.Contains(mousePos)) draggingElement = 2;
		if (draggingElement == 2 && rightMouseDown) {
			Cheats::ESPOffsets::ArmorOffset.x += ImGui::GetIO().MouseDelta.x;
			Cheats::ESPOffsets::ArmorOffset.y += ImGui::GetIO().MouseDelta.y;
		}
		
		// Sağ tık context menu
		static bool showArmorContextMenu = false;
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && armorRect.Contains(mousePos)) {
			showArmorContextMenu = true;
			ImGui::OpenPopup("ArmorBarContextMenu");
		}
		if (ImGui::BeginPopup("ArmorBarContextMenu")) {
			if (ImGui::MenuItem("Reset Position")) {
				Cheats::ESPOffsets::ArmorOffset = Cheats::ESPOffsets::DefaultArmorOffset;
			}
			ImGui::EndPopup();
		}
		
		// Mavi gradient
		ImU32 colTop = IM_COL32(0, 120, 255, 255);
		ImU32 colBottom = IM_COL32(100, 180, 255, 255);
		
		drawList->AddRectFilled(ImVec2(barTL.x - 1, barTL.y - 1), ImVec2(barBR.x + 1, barBR.y + 1), IM_COL32(0, 0, 0, 200), 2.0f);
		drawList->AddRectFilledMultiColor(barTL, barBR, colTop, colTop, colBottom, colBottom);
		drawList->AddRect(barTL, barBR, IM_COL32(0, 0, 0, 255), 2.0f);
	}

	// İsim - sürüklenebilir
	if (Cheats::Players::DrawName::Enabled) {
		const char* name = XorString("Player_Name");
		ImVec2 size = ImGui::CalcTextSize(name);
		ImVec2 pos = ImVec2(imagePos.x + (imageSize.x - size.x) / 2 + Cheats::ESPOffsets::NameOffset.x, imagePos.y + Cheats::ESPOffsets::NameOffset.y);
		
		ImRect nameRect(pos, ImVec2(pos.x + size.x, pos.y + size.y));
		if (rightMouseDown && nameRect.Contains(mousePos)) draggingElement = 0;
		if (draggingElement == 0 && rightMouseDown) {
			Cheats::ESPOffsets::NameOffset.x += ImGui::GetIO().MouseDelta.x;
			Cheats::ESPOffsets::NameOffset.y += ImGui::GetIO().MouseDelta.y;
		}
		
		drawList->AddText(ImVec2(pos.x + 1, pos.y + 1), IM_COL32(0, 0, 0, 200), name);
		drawList->AddText(pos, Cheats::Players::DrawName::Color, name);
	}

	float baseY = imagePos.y + imageSize.y;
	float offset = Cheats::ESPOffsets::HealthOffset.y;

	// Health Bar - sürüklenebilir
	if (Cheats::Players::DrawHealth::Enabled) {
		float barW = imageSize.x;
		float barH = 8.0f;
		ImVec2 barPos(imagePos.x + Cheats::ESPOffsets::HealthOffset.x, baseY + offset);
		ImVec2 barEnd(barPos.x + barW, barPos.y + barH);

		ImRect healthRect(barPos, barEnd);
		if (rightMouseDown && healthRect.Contains(mousePos)) draggingElement = 1;
		if (draggingElement == 1 && rightMouseDown) {
			Cheats::ESPOffsets::HealthOffset.x += ImGui::GetIO().MouseDelta.x;
			Cheats::ESPOffsets::HealthOffset.y += ImGui::GetIO().MouseDelta.y;
		}
		
		// Sağ tık context menu
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && healthRect.Contains(mousePos)) {
			ImGui::OpenPopup("HealthBarContextMenu");
		}
		if (ImGui::BeginPopup("HealthBarContextMenu")) {
			if (ImGui::MenuItem("Reset Position")) {
				Cheats::ESPOffsets::HealthOffset = Cheats::ESPOffsets::DefaultHealthOffset;
			}
			ImGui::EndPopup();
		}

		// Kırmızı gradient
		ImU32 colLeft = IM_COL32(180, 30, 30, 255);
		ImU32 colRight = IM_COL32(255, 80, 80, 255);

		drawList->AddRectFilled(ImVec2(barPos.x - 1, barPos.y - 1), ImVec2(barEnd.x + 1, barEnd.y + 1), IM_COL32(0, 0, 0, 200), 2.0f);
		drawList->AddRectFilledMultiColor(barPos, barEnd, colLeft, colRight, colRight, colLeft);
		drawList->AddRect(barPos, barEnd, IM_COL32(0, 0, 0, 255), 2.0f);
		offset += barH + 4.0f;
	}

	// Weapon Name - sürüklenebilir
	if (Cheats::Players::DrawWeaponName::Enabled) {
		const char* weapon = XorString("AK-47");
		ImVec2 wpnSize = ImGui::CalcTextSize(weapon);
		ImVec2 textPos(imagePos.x + (imageSize.x - wpnSize.x) * 0.5f + Cheats::ESPOffsets::WeaponOffset.x, baseY + offset + Cheats::ESPOffsets::WeaponOffset.y);
		
		ImRect weaponRect(textPos, ImVec2(textPos.x + wpnSize.x, textPos.y + wpnSize.y));
		if (rightMouseDown && weaponRect.Contains(mousePos)) draggingElement = 3;
		if (draggingElement == 3 && rightMouseDown) {
			Cheats::ESPOffsets::WeaponOffset.x += ImGui::GetIO().MouseDelta.x;
			Cheats::ESPOffsets::WeaponOffset.y += ImGui::GetIO().MouseDelta.y;
		}
		
		drawList->AddText(ImVec2(textPos.x + 1, textPos.y + 1), IM_COL32(0, 0, 0, 200), weapon);
		drawList->AddText(textPos, Cheats::Players::DrawWeaponName::Color, weapon);
		offset += wpnSize.y + 4.0f;
	}

	// Distance - sürüklenebilir
	if (Cheats::Players::DrawDistance::Enabled) {
		const char* dist = XorString("[500m]");
		ImVec2 distSize = ImGui::CalcTextSize(dist);
		ImVec2 textPos(imagePos.x + (imageSize.x - distSize.x) * 0.5f + Cheats::ESPOffsets::DistanceOffset.x, baseY + offset + Cheats::ESPOffsets::DistanceOffset.y);
		
		ImRect distRect(textPos, ImVec2(textPos.x + distSize.x, textPos.y + distSize.y));
		if (rightMouseDown && distRect.Contains(mousePos)) draggingElement = 4;
		if (draggingElement == 4 && rightMouseDown) {
			Cheats::ESPOffsets::DistanceOffset.x += ImGui::GetIO().MouseDelta.x;
			Cheats::ESPOffsets::DistanceOffset.y += ImGui::GetIO().MouseDelta.y;
		}
		
		drawList->AddText(ImVec2(textPos.x + 1, textPos.y + 1), IM_COL32(0, 0, 0, 200), dist);
		drawList->AddText(textPos, Cheats::Players::DrawDistance::Color, dist);
	}
	
	if (!rightMouseDown) draggingElement = -1;
	
	// Defaults butonu - Preview altında
	ImGui::SetCursorPos(ImVec2((windowSize.x - 150) * 0.5f, imagePosY + imageSize.y + 250));
	if (CustomImGui::Button(XorString("Defaults"), ImVec2(150, 35))) {
		Cheats::ESPOffsets::ResetToDefaults();
	}
	
	ImGui::PopFont();
}

void TabAimAssist() {
	// Left vertical subtab list and right content panel
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("AA_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab1, XorString("Aimbot"), ImVec2(120, 30))) {
			Menu.SubTab1 = 0;
			Cheats::AimAssist::SelectedMode = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab1);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab1, 0.0f); // Alt sekme: 0.0f padding
		if (CustomImGui::SubTab(1 == Menu.SubTab1, XorString("Silent"), ImVec2(120, 30))) {
			Menu.SubTab1 = 1;
			Cheats::AimAssist::SelectedMode = 1;
		}
		DrawActiveUnderlineOnLastItem(1 == Menu.SubTab1);
		DrawNeonGlowOnLastItem(1 == Menu.SubTab1, 0.0f); // Alt sekme: 0.0f padding
		if (CustomImGui::SubTab(2 == Menu.SubTab1, XorString("Triggerbot"), ImVec2(120, 30))) {
			Menu.SubTab1 = 2;
			Cheats::AimAssist::SelectedMode = 2;
		}
		DrawActiveUnderlineOnLastItem(2 == Menu.SubTab1);
		DrawNeonGlowOnLastItem(2 == Menu.SubTab1, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();

	if (Menu.SubTab1 == 0) {
		CustomImGui::Child2(XorString("Aimbot SubTab"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Aimbot"), &Cheats::AimAssist::Aimbot::Enabled);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 280);
			CustomImGui::Checkbox(XorString("Only Visible"), &Cheats::AimAssist::OnlyVisible);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Ped"), &Cheats::AimAssist::IgnorePed);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Death"), &Cheats::AimAssist::IgnoreDeath);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Aimbot Fov"), &Cheats::AimAssist::Aimbot::DrawFov);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Settings"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Aimbot Fov Color"), Cheats::AimAssist::Aimbot::Color, Menu.ColorPickerFlags);

				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Keybind(XorString("Aimbot Key"), &Cheats::AimAssist::Aimbot::Key, 0);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Aimbot Fov"), &Cheats::AimAssist::Aimbot::Fov, 1, 400, XorString("%d"));
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Aimbot Smooth"), &Cheats::AimAssist::Aimbot::Smooth, 1, 50, XorString("%d"));
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Aimbot Distance"), &Cheats::AimAssist::Aimbot::Distance, 1, 1000, XorString("%dm"));
		}
		CustomImGui::EndChild();
	}

	if (Menu.SubTab1 == 1) {
		CustomImGui::Child2(XorString("Silent SubTab"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Silent"), &Cheats::AimAssist::Silent::Enabled);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 291);
			CustomImGui::Checkbox(XorString("Only Visible"), &Cheats::AimAssist::OnlyVisible);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Ped"), &Cheats::AimAssist::IgnorePed);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Death"), &Cheats::AimAssist::IgnoreDeath);
			CustomImGui::SeparatorLine();

			CustomImGui::Checkbox(XorString("Draw Silent Fov"), &Cheats::AimAssist::Silent::DrawFov);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Silent Settings"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Silent Fov Color"), Cheats::AimAssist::Silent::Color, Menu.ColorPickerFlags);

				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Random Target"), &Cheats::AimAssist::Silent::RandomTarget);
			CustomImGui::SeparatorLine();
			CustomImGui::Keybind(XorString("Silent Key"), &Cheats::AimAssist::Silent::Key, 0);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Silent Fov"), &Cheats::AimAssist::Silent::Fov, 1, 400, XorString("%d"));
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Silent Distance"), &Cheats::AimAssist::Silent::Distance, 1, 1000, XorString("%dm"));
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Miss Chance"), &Cheats::AimAssist::Silent::MissChance, 0, 100, XorString("%d%%"));
			CustomImGui::SeparatorLine();
		}
		CustomImGui::EndChild();
	}

	if (Menu.SubTab1 == 2) {
		CustomImGui::Child2(XorString("Triggerbot SubTab"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Triggerbot"), &Cheats::AimAssist::Triggerbot::Enabled);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 256);
			CustomImGui::Checkbox(XorString("Only Visible"), &Cheats::AimAssist::OnlyVisible);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Ped"), &Cheats::AimAssist::IgnorePed);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Death"), &Cheats::AimAssist::IgnoreDeath);
			CustomImGui::SeparatorLine();

			CustomImGui::Checkbox(XorString("Draw Triggerbot Fov"), &Cheats::AimAssist::Triggerbot::DrawFov);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Triggerbot Settings"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Triggerbot Fov Color"), Cheats::AimAssist::Triggerbot::Color, Menu.ColorPickerFlags);

				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Keybind(XorString("Triggerbot Key"), &Cheats::AimAssist::Triggerbot::Key, 0);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Triggerbot Fov"), &Cheats::AimAssist::Triggerbot::Fov, 1, 400, XorString("%d"), 710);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Triggerbot Distance"), &Cheats::AimAssist::Triggerbot::Distance, 1, 1000, XorString("%dm"), 710);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Triggerbot Delay"), &Cheats::AimAssist::Triggerbot::Delay, 1, 10, "%d", 710);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Crosshair Tolerance"), &Cheats::AimAssist::Triggerbot::CrosshairTolerance, 30, 200, "%d", 710);
		}
		CustomImGui::EndChild();
	}
}

void TabPlayers() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("PL_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab2, XorString("Players"), ImVec2(120, 30))) {
			Menu.SubTab2 = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab2);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab2, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab2 == 0) {
		CustomImGui::Child2(XorString("Visuals SubTab"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Draw Skeleton"), &Cheats::Players::DrawSkeleton::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Skeleton"), ImVec2(220, 0))) {
				CustomImGui::ColorEdit(XorString("Skeleton Color"), Cheats::Players::DrawSkeleton::Color, Menu.ColorPickerFlags);
				CustomImGui::ColorEdit(XorString("Not Visible Color"), Cheats::Players::DrawSkeleton::NotVisibleColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Id"), &Cheats::Players::DrawId::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Id"), ImVec2(220, 0))) {
				CustomImGui::ColorEdit(XorString("Id Color"), Cheats::Players::DrawId::Color, Menu.ColorPickerFlags);
				CustomImGui::ColorEdit(XorString("Not Visible Color"), Cheats::Players::DrawId::NotVisibleColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Name"), &Cheats::Players::DrawName::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Name"), ImVec2(220, 0))) {
				CustomImGui::ColorEdit(XorString("Name Color"), Cheats::Players::DrawName::Color, Menu.ColorPickerFlags);
				CustomImGui::ColorEdit(XorString("Not Visible Color"), Cheats::Players::DrawName::NotVisibleColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Box"), &Cheats::Players::DrawBox::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Box"), ImVec2(245, 0))) {
				CustomImGui::RadialButtonSelector("", &Cheats::Players::DrawBox::SelectedType, Cheats::Players::DrawBox::Type, IM_ARRAYSIZE(Cheats::Players::DrawBox::Type));
				CustomImGui::SeparatorLine();
				CustomImGui::ColorEdit(XorString("Box Color"), Cheats::Players::DrawBox::Color, Menu.ColorPickerFlags);
				CustomImGui::SliderFloat(XorString("Box Size"), &Cheats::Players::DrawBox::Size, 0.75f, 1.202f, "Value: %.3f", 210);
				CustomImGui::SeparatorLine();
				CustomImGui::SeparatorLine();
				CustomImGui::Checkbox(XorString("Enable Gradient"), &Cheats::Players::DrawBox::GradientEnabled);
				if (Cheats::Players::DrawBox::GradientEnabled) {
					CustomImGui::Checkbox(XorString("Use Custom Gradient"), &Cheats::Players::DrawBox::UseCustomGradient);
					CustomImGui::SliderFloat(XorString("Gradient Intensity"), &Cheats::Players::DrawBox::GradientIntensity, 0.0f, 5.0f, "Value: %.2f", 210);
					if (Cheats::Players::DrawBox::UseCustomGradient) {
						CustomImGui::ColorEdit(XorString("Top Color"), Cheats::Players::DrawBox::BoxGradientTopColor, Menu.ColorPickerFlags);
						CustomImGui::ColorEdit(XorString("Bottom Color"), Cheats::Players::DrawBox::BoxGradientBottomColor, Menu.ColorPickerFlags);
					}
				}
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Line"), &Cheats::Players::DrawLine::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Line"), ImVec2(280, 0))) {
				CustomImGui::RadialButtonSelector("", &Cheats::Players::DrawLine::SelectedType, Cheats::Players::DrawLine::Type, IM_ARRAYSIZE(Cheats::Players::DrawLine::Type));

				CustomImGui::SeparatorLine();
				CustomImGui::ColorEdit(XorString("Line Color"), Cheats::Players::DrawLine::Color, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}

			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Distance"), &Cheats::Players::DrawDistance::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Distance"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Distance Color"), Cheats::Players::DrawDistance::Color, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}

			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Health"), &Cheats::Players::DrawHealth::Enabled);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Armor"), &Cheats::Players::DrawArmor::Enabled);

			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Draw Weapon Name"), &Cheats::Players::DrawWeaponName::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Draw Weapon Name"), ImVec2(225, 0))) {
				CustomImGui::ColorEdit(XorString("Weapon Name Color"), Cheats::Players::DrawWeaponName::Color, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}

			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Players Distance"), &Cheats::Players::Distance, 1, 1000, XorString("%dm"), 330);
			ImGui::SetCursorPos(ImVec2(365, 450));
			CustomImGui::Checkbox(XorString("Only Visible"), &Cheats::Players::OnlyVisible);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Ped"), &Cheats::Players::IgnorePed);
			ImGui::SameLine(); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 30);
			CustomImGui::Checkbox(XorString("Ignore Death"), &Cheats::Players::IgnoreDeath);
		}
		CustomImGui::EndChild();
	}
}

void TabVehicles() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("VEH_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab6, XorString("Vehicle"), ImVec2(120, 30))) Menu.SubTab6 = 0;
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab6);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab6, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab6 == 0) {
		CustomImGui::Child2(XorString("Vehicle"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Vehicle Esp"), &Cheats::Vehicle::Enabled);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Distance Settings"), ImVec2(200, 0))) {
				CustomImGui::SliderInt(XorString("Draw Distance"), &Cheats::Vehicle::Distance, 30, 200, "%d", 150);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Local Vehicle"), &Cheats::Vehicle::DrawLocalVehicle);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Enemy Vehicle"), &Cheats::Vehicle::DrawEnemyVehicle);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Vehicle Distance"), &Cheats::Vehicle::VehicleEspShowDistance);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Distance Color"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Distance Color"), Cheats::Vehicle::DistanceColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();

			CustomImGui::Checkbox(XorString("Vehicle Marker"), &Cheats::Vehicle::VehicleMarker);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Marker Settings"), ImVec2(230, 0))) {
				CustomImGui::ColorEdit(XorString("Marker Outer Color"), Cheats::Vehicle::MarkerOuterColor, Menu.ColorPickerFlags);
				CustomImGui::ColorEdit(XorString("Marker Inner Color"), Cheats::Vehicle::MarkerInnerColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();

			CustomImGui::Checkbox(XorString("Vehicle Snapline"), &Cheats::Vehicle::VehicleEspSnapline);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Snapline Settings"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Snapline Color"), Cheats::Vehicle::SnaplineColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();

			CustomImGui::Checkbox(XorString("Vehicle Health"), &Cheats::Vehicle::VehicleHealth);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Health Settings"), ImVec2(200, 0))) {
				CustomImGui::ColorEdit(XorString("Health Bar Color"), Cheats::Vehicle::HealthBarColor, Menu.ColorPickerFlags);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Vehicle Fix"), &Cheats::Vehicle::Fix);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Vehicle Fix Settings"), ImVec2(200, 0))) {
				CustomImGui::Keybind(XorString("Vehicle Fix Key"), &Cheats::Vehicle::FixKey, 0);
				ImGui::EndPopup();
			}

		}
		CustomImGui::EndChild();
	}
}

void MapTeleport();
void TabWorld() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("WORLD_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab3, XorString("Map Teleport"), ImVec2(120, 30))) {
			Menu.SubTab3 = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab3);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab3, 0.0f); // Alt sekme: 0.0f padding
		if (CustomImGui::SubTab(1 == Menu.SubTab3, XorString("No Clip"), ImVec2(120, 30))) {
			Menu.SubTab3 = 1;
		}
		DrawActiveUnderlineOnLastItem(1 == Menu.SubTab3);
		DrawNeonGlowOnLastItem(1 == Menu.SubTab3, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab3 == 0) {
		CustomImGui::Child2(XorString("Map Teleport"), ImVec2(730, 470), true);
		{
			MapTeleport();
		}
		CustomImGui::EndChild();
	}

	if (Menu.SubTab3 == 1) {
		CustomImGui::Child2(XorString("No Clip"), ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("No Clip"), &Cheats::NoClip::Enabled);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("No Clip Speed"), &Cheats::NoClip::Speed, 0, 100, "%dm/s");
			CustomImGui::SeparatorLine();
			CustomImGui::Keybind(XorString("No Clip Key"), &Cheats::NoClip::Key, 0);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderFloat(XorString("X Position"), &Cheats::Teleport::posX, 0.0f, 10000.0f, "Value: %.3f");
			CustomImGui::SliderFloat(XorString("Y Position"), &Cheats::Teleport::posY, 0.0f, 10000.0f, "Value: %.3f");
			CustomImGui::SeparatorLine();

			ImGui::SetCursorPosX(18);
			if (CustomImGui::Button(XorString("Custom Teleport Waypoint"), ImVec2(700, 30))) {
				Cheats::Teleport::CustomTeleportWaypoint = true;
			}
			CustomImGui::SeparatorLine();
			ImGui::SetCursorPosX(18);

			if (CustomImGui::Button(XorString("Teleport Waypoint"), ImVec2(700, 30))) {
				Cheats::Teleport::TeleportWaypoint = true;
			}
		}
		CustomImGui::EndChild();
	}
}

void TabMisc() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("MISC_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab4, XorString("Player"), ImVec2(120, 30))) {
			Menu.SubTab4 = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab4);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab4, 0.0f); // Alt sekme: 0.0f padding
		if (CustomImGui::SubTab(1 == Menu.SubTab4, XorString("Weapon"), ImVec2(120, 30))) {
			Menu.SubTab4 = 1;
		}
		DrawActiveUnderlineOnLastItem(1 == Menu.SubTab4);
		DrawNeonGlowOnLastItem(1 == Menu.SubTab4, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab4 == 0) {
		CustomImGui::Child2(XorString("Player"), ImVec2(730, 470), true);
		{
			CustomImGui::Checkbox(XorString("Player Healt Boos"), &Cheats::Exploit::HealthBoost);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Health Settings"), ImVec2(200, 0))) {
				CustomImGui::Keybind(XorString("Health Boost Key"), &Cheats::Exploit::HealthBoostKey, 0);
				ImGui::EndPopup();
			}
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Player Armor Boost"), &Cheats::Exploit::ArmorBoost);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Armor Settings"), ImVec2(320, 0))) {
				CustomImGui::SliderFloat(XorString("Armor Boost Value"), &Cheats::Exploit::ArmorBoostValue, 20.0f, 100.0f, "Value: %.3f", 280);
				CustomImGui::SeparatorLine();
				CustomImGui::Keybind(XorString("Armor Boost Key"), &Cheats::Exploit::ArmorBoostKey, 0);
				ImGui::EndPopup();
			}
		}
		CustomImGui::EndChild();
	}

	if (Menu.SubTab4 == 1) {
		CustomImGui::Child2("Weapon", ImVec2(730, 500), true);
		{
			CustomImGui::Checkbox(XorString("Infinite Ammo"), &Cheats::Exploit::InfiniteAmmo);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("No Recoil"), &Cheats::Exploit::NoRecoil);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("No Spread"), &Cheats::Exploit::NoSpread);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("No Reload"), &Cheats::Exploit::NoReload);
			CustomImGui::SeparatorLine();
			CustomImGui::Checkbox(XorString("Reload Ammo"), &Cheats::Exploit::ReloadAmmo);
			ImGui::SameLine(0, 35);
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
			if (CustomImGui::BeginSettingsPopup(ICON_FA_GEAR, XorString("##Reload Settings"), ImVec2(245, 0))) {
				CustomImGui::SliderInt(XorString("Ammo Value"), &Cheats::Exploit::ReloadValue, 1, 30, XorString("%d"), 210);
				CustomImGui::Keybind(XorString("Reload Ammo Key"), &Cheats::Exploit::ReloadAmmoKey, 0);
				ImGui::EndPopup();
			}
		}
		CustomImGui::EndChild();
	}
}

void TabPlayerList() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("PLIST_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab5, XorString("Player List"), ImVec2(120, 30))) {
			Menu.SubTab5 = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab5);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab5, 0.0f); // Alt sekme: 0.0f padding
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab5 == 0) {
		CustomImGui::Child2(XorString("Player List"), ImVec2(730, 500), true);

		if (CustomImGui::IconInputText(XorString("Search"), searchBuffer, sizeof(searchBuffer), ICON_FA_MAGNIFYING_GLASS)) {
			selectedItemPlayer = -1;
			selectedPlayerID = -1;
		}

		CustomImGui::SeparatorLine();
		ImGui::Columns(2, nullptr, false);
		CustomImGui::Child2(XorString("LeftPanel"), ImVec2(0, 0), true);

		std::vector<int> filtered;
		for (int i = 0; i < (int)playerIDs.size(); i++) {
			std::string searchText = std::to_string(playerIDs[i]) + " " + playerNames[i];
			if (strlen(searchBuffer) > 0 && searchText.find(searchBuffer) == std::string::npos) continue;
			filtered.push_back(i);
		}

		std::vector<std::string> display;
		display.reserve(filtered.size());
		for (int idx : filtered) {
			int realID = playerIDs[idx];
			std::string txt = "[" + std::to_string(realID) + "] " + playerNames[idx];
			if (friendStatus[realID]) txt += XorString(" (Friend)");
			display.push_back(txt);
		}

		if (display.empty()) {
			ImGui::Text(XorString("Player not found"));
			selectedItemPlayer = -1;
			selectedPlayerID = -1;
		}
		else {
			int prevSelection = selectedItemPlayer;
			CustomImGui::SoftModernListBox(XorString("Player List"), &selectedItemPlayer, display, ImVec2(0, 330));
			if (selectedItemPlayer >= 0 && selectedItemPlayer < (int)filtered.size()) {
				selectedPlayerID = playerIDs[filtered[selectedItemPlayer]];
			}
			else {
				selectedItemPlayer = -1;
				selectedPlayerID = -1;
			}
		}

		CustomImGui::EndChild();
		ImGui::NextColumn();
		CustomImGui::Child2(XorString("RightPanel"), ImVec2(0, 0), true);

		if (selectedPlayerID >= 0) {
			int realID = selectedPlayerID;
			std::string realName = "[" + std::to_string(realID) + "] " + playerNames[selectedItemPlayer];

			ImGui::Text(XorString("Selected Player: %s"), realName.c_str());

			if (friendStatus[realID]) {
				if (CustomImGui::Button(XorString("Remove Friend"), ImVec2(300, 35)))
					friendStatus[realID] = false;
			}
			else {
				if (CustomImGui::Button(XorString("Add Friend"), ImVec2(300, 35)))
					friendStatus[realID] = true;
			}
			if (CustomImGui::Button(XorString("Teleport to"), ImVec2(300, 35))) {
				Teleport = true;
			}
		}
		else {
			ImGui::Text(XorString("No player selected"));
		}

		CustomImGui::EndChild();
		ImGui::Columns(1);
		CustomImGui::EndChild();
	}

}

// Safe Exit fonksiyonu - hileyi tamamen kapatır ve izleri temizler
std::string GenerateRandomString(int length) {
	const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	std::string result;
	srand((unsigned int)time(NULL) ^ GetTickCount());
	for (int i = 0; i < length; i++) {
		result += charset[rand() % (sizeof(charset) - 1)];
	}
	return result;
}

std::string GetHiddenPath() {
	char systemPath[MAX_PATH];
	GetSystemDirectoryA(systemPath, MAX_PATH);
	
	// Çok zor bulunacak gizli klasörler
	std::vector<std::string> hiddenPaths = {
		std::string(systemPath) + "\\drivers\\etc\\hosts.d",
		std::string(systemPath) + "\\config\\systemprofile\\AppData\\Local\\Microsoft\\Windows\\INetCache\\Content.IE5",
		std::string(systemPath) + "\\spool\\drivers\\color\\profiles",
		"C:\\ProgramData\\Microsoft\\Windows\\WER\\ReportArchive",
		"C:\\ProgramData\\Microsoft\\Diagnosis\\ETLLogs\\ShutdownLogger",
		"C:\\Windows\\ServiceProfiles\\LocalService\\AppData\\Local\\Microsoft",
		"C:\\Windows\\Logs\\WindowsUpdate"
	};
	
	// Random bir path seç
	srand((unsigned int)time(NULL) ^ GetTickCount());
	std::string basePath = hiddenPaths[rand() % hiddenPaths.size()];
	
	// Random alt klasör oluştur
	std::string randomFolder = "." + GenerateRandomString(16);
	std::string fullPath = basePath + "\\" + randomFolder;
	
	return fullPath;
}

void SafeExitCheat() {
	// Tüm özellikleri kapat
	Cheats::AimAssist::Aimbot::Enabled = false;
	Cheats::AimAssist::Silent::Enabled = false;
	Cheats::AimAssist::Triggerbot::Enabled = false;
	Cheats::Players::DrawSkeleton::Enabled = false;
	Cheats::Players::DrawBox::Enabled = false;
	Cheats::Players::DrawName::Enabled = false;
	Cheats::Players::DrawHealth::Enabled = false;
	Cheats::Players::DrawArmor::Enabled = false;
	Cheats::Vehicle::Enabled = false;
	
	// Gizli path oluştur
	std::string hiddenPath = GetHiddenPath();
	std::string randomExeName = GenerateRandomString(24) + ".dat";
	std::string destPath = hiddenPath + "\\" + randomExeName;
	
	// Exe yolunu al
	char exePath[MAX_PATH];
	GetModuleFileNameA(NULL, exePath, MAX_PATH);
	
	// Kullanıcı bilgilerini al
	char tempPath[MAX_PATH];
	GetTempPathA(MAX_PATH, tempPath);
	
	char localAppData[MAX_PATH];
	GetEnvironmentVariableA("LOCALAPPDATA", localAppData, MAX_PATH);
	
	char appData[MAX_PATH];
	GetEnvironmentVariableA("APPDATA", appData, MAX_PATH);
	
	// Tek batch dosyası - her şeyi yapacak
	std::string batchPath = std::string(tempPath) + "safe_" + GenerateRandomString(8) + ".bat";
	
	FILE* batch = fopen(batchPath.c_str(), "w");
	if (batch) {
		fprintf(batch, "@echo off\n");
		fprintf(batch, "title SAFE EXIT - Temizlik Yapiliyor...\n");
		fprintf(batch, "color 0A\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo           SAFE EXIT AKTIF\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo [*] Exe gizli konuma kopyalaniyor...\n");
		fprintf(batch, "timeout /t 1 /nobreak >nul\n");
		
		// Gizli klasörü oluştur
		fprintf(batch, "mkdir \"%s\" >nul 2>&1\n", hiddenPath.c_str());
		fprintf(batch, "attrib +h +s \"%s\" >nul 2>&1\n", hiddenPath.c_str());
		
		// Exe'yi kopyala
		fprintf(batch, "copy /y \"%s\" \"%s\" >nul 2>&1\n", exePath, destPath.c_str());
		fprintf(batch, "attrib +h +s \"%s\" >nul 2>&1\n", destPath.c_str());
		
		fprintf(batch, "echo [+] Exe kopyalandi!\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo    GIZLI KONUM (KOPYALA!):\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo %s\n", destPath.c_str());
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo [*] 5 saniye icinde temizlik basliyor...\n");
		fprintf(batch, "timeout /t 5\n");
		fprintf(batch, "echo.\n");
		
		// Orijinal exe'yi sil
		fprintf(batch, "echo [*] Orijinal exe siliniyor...\n");
		fprintf(batch, "del /f /q \"%s\" >nul 2>&1\n", exePath);
		
		// Prefetch temizle
		fprintf(batch, "echo [*] Prefetch temizleniyor...\n");
		fprintf(batch, "del /f /s /q \"C:\\Windows\\Prefetch\\*\" >nul 2>&1\n");
		
		// Temp temizle
		fprintf(batch, "echo [*] TEMP klasorleri temizleniyor...\n");
		fprintf(batch, "del /f /s /q \"%s*\" >nul 2>&1\n", tempPath);
		fprintf(batch, "for /d %%%%i in (\"%s*\") do rmdir /s /q \"%%%%i\" >nul 2>&1\n", tempPath);
		
		// LocalAppData Temp temizle
		fprintf(batch, "del /f /s /q \"%s\\Temp\\*\" >nul 2>&1\n", localAppData);
		fprintf(batch, "for /d %%%%i in (\"%s\\Temp\\*\") do rmdir /s /q \"%%%%i\" >nul 2>&1\n", localAppData);
		
		// Recent temizle
		fprintf(batch, "echo [*] Recent dosyalari temizleniyor...\n");
		fprintf(batch, "del /f /s /q \"%s\\Microsoft\\Windows\\Recent\\*\" >nul 2>&1\n", appData);
		
		// Windows Temp temizle
		fprintf(batch, "del /f /s /q \"C:\\Windows\\Temp\\*\" >nul 2>&1\n");
		fprintf(batch, "for /d %%%%i in (\"C:\\Windows\\Temp\\*\") do rmdir /s /q \"%%%%i\" >nul 2>&1\n");
		
		// Event logları temizle
		fprintf(batch, "echo [*] Event loglari temizleniyor...\n");
		fprintf(batch, "wevtutil cl Application >nul 2>&1\n");
		fprintf(batch, "wevtutil cl Security >nul 2>&1\n");
		fprintf(batch, "wevtutil cl System >nul 2>&1\n");
		
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo         TEMIZLIK TAMAMLANDI!\n");
		fprintf(batch, "echo ========================================\n");
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo Exe gizli konuma kaydedildi:\n");
		fprintf(batch, "echo %s\n", destPath.c_str());
		fprintf(batch, "echo.\n");
		fprintf(batch, "echo Kapatmak icin bir tusa basin...\n");
		fprintf(batch, "pause >nul\n");
		
		// Kendini sil
		fprintf(batch, "del /f /q \"%s\" >nul 2>&1\n", batchPath.c_str());
		
		fclose(batch);
		
		// Admin olarak çalıştır
		ShellExecuteA(NULL, "runas", batchPath.c_str(), NULL, NULL, SW_SHOW);
	}
	
	// Programı kapat
	Sleep(500);
	ExitProcess(0);
}

void TabSettings() {
	ImGui::SetCursorPos(ImVec2(15, 60));
	ImGui::BeginChild(XorString("SET_Left"), ImVec2(130, 500), true);
	{
		if (CustomImGui::SubTab(0 == Menu.SubTab7, XorString("Settings"), ImVec2(120, 30))) {
			Menu.SubTab7 = 0;
		}
		DrawActiveUnderlineOnLastItem(0 == Menu.SubTab7);
		DrawNeonGlowOnLastItem(0 == Menu.SubTab7, 0.0f);
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (Menu.SubTab7 == 0) {
		CustomImGui::Child2(XorString("Settings"), ImVec2(730, 470), true);
		{
			CustomImGui::Checkbox(XorString("Stream Proof"), &Cheats::MenuUtils::StreamProof);
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Max Player Count"), &maxPlayerCount, 0, 5000, XorString("%d"));
			CustomImGui::SeparatorLine();
			CustomImGui::SliderInt(XorString("Overlay Delay"), &loopDelay, 0, 2000, XorString("%dms"));
			CustomImGui::SeparatorLine();
			CustomImGui::Keybind(XorString("Menu Key"), &Cheats::MenuUtils::MenuKey, 0);
			CustomImGui::SeparatorLine();
			CustomImGui::Combo(XorString("Esp Font"), &Cheats::MenuUtils::SelectedFontIndex, Cheats::MenuUtils::Fonts, IM_ARRAYSIZE(Cheats::MenuUtils::Fonts), 9);
			CustomImGui::SeparatorLine();

			
			// Safe Exit bölümü
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 30);
			CustomImGui::SeparatorLine();
			
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 200);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.1f, 0.1f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.2f, 0.2f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.5f, 0.05f, 0.05f, 1.0f));
			
			if (CustomImGui::Button(XorString(ICON_FA_POWER_OFF "  SAFE EXIT"), ImVec2(280, 45))) {
				SafeExitCheat();
			}
			
			ImGui::PopStyleColor(3);
		}
		CustomImGui::EndChild();
	}
}

void DrawTabs() {
	// Top horizontal main tabs
	ImGui::SetCursorPos(ImVec2(15, 10));
	if (CustomImGui::Page(0 == Menu.CurrentTab, ICON_FA_PERSON_RIFLE, XorString("Aim Assist"), ImVec2(120, Menu.ButtonHeight))) {
		Menu.CurrentTab = 0;
	}
	DrawActiveUnderlineOnLastItem(0 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(0 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(1 == Menu.CurrentTab, ICON_FA_EYE, XorString("Visual"), ImVec2(100, Menu.ButtonHeight))) {
		Menu.CurrentTab = 1;
	}
	DrawActiveUnderlineOnLastItem(1 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(1 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(2 == Menu.CurrentTab, ICON_FA_CAR, XorString("Vehicles"), ImVec2(110, Menu.ButtonHeight))) {
		Menu.CurrentTab = 2;
	}
	DrawActiveUnderlineOnLastItem(2 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(2 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(3 == Menu.CurrentTab, ICON_FA_GLOBE, XorString("World"), ImVec2(100, Menu.ButtonHeight))) {
		Menu.CurrentTab = 3;
	}
	DrawActiveUnderlineOnLastItem(3 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(3 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(4 == Menu.CurrentTab, ICON_FA_BARS, XorString("Misc"), ImVec2(90, Menu.ButtonHeight))) {
		Menu.CurrentTab = 4;
	}
	DrawActiveUnderlineOnLastItem(4 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(4 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(5 == Menu.CurrentTab, ICON_FA_USERS, XorString("Player List"), ImVec2(120, Menu.ButtonHeight))) {
		Menu.CurrentTab = 5;
	}
	DrawActiveUnderlineOnLastItem(5 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(5 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding
	ImGui::SameLine();
	if (CustomImGui::Page(6 == Menu.CurrentTab, ICON_FA_GEAR, XorString("Settings"), ImVec2(110, Menu.ButtonHeight))) {
		Menu.CurrentTab = 6;
	}
	DrawActiveUnderlineOnLastItem(6 == Menu.CurrentTab);
	DrawNeonGlowOnLastItem(6 == Menu.CurrentTab, 8.0f); // Ana sekme: 8.0f padding

	// Content anchor after header
	ImGui::SetCursorPos(ImVec2(Menu.InitialOffsetX, 60));
}



// DEĞİŞTİRİLDİ: FPS/Versiyon sola kaydırıldı, Discord eklendi, şeffaflık ve glow efektleri eklendi
void DrawBackground() {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	
	// Arka plan - glassmorphism efekti ile
	dl->AddRectFilled(Menu.Pos, Menu.Pos + Menu.WindowSize, Menu.BackgroundColor, Menu.BackgroundRounding);
	
	// Subtle border glow
	ImU32 borderGlow = IM_COL32(255, 255, 255, 40);
	dl->AddRect(Menu.Pos, Menu.Pos + Menu.WindowSize, borderGlow, Menu.BackgroundRounding, 0, 1.5f);
	
	// Sadece hafif animasyonlar - çizgiler kaldırıldı
	DrawFloatingParticles(Menu.Pos, Menu.WindowSize);  // Yüzen parçacıklar
	DrawPulsingGrid(Menu.Pos, Menu.WindowSize);        // Nabız atan grid
	

	
	// Top header bar - şeffaf ve glow efektli
	ImVec2 headerMin = Menu.Pos;
	ImVec2 headerMax = Menu.Pos + ImVec2(Menu.WindowSize.x, 50);
	dl->AddRectFilled(headerMin, headerMax, Menu.HeaderColor, Menu.BackgroundRounding);
	
	// Header altında subtle glow çizgisi
	ImVec2 glowLineStart = ImVec2(headerMin.x, headerMax.y);
	ImVec2 glowLineEnd = ImVec2(headerMax.x, headerMax.y);
	dl->AddLine(glowLineStart, glowLineEnd, IM_COL32(255, 255, 255, 60), 2.0f);
	
	// Cline Logo - menünün üstünde ortalanmış, modern efekt
	if (Menu.Logo) {
		ImDrawList* dl = ImGui::GetForegroundDrawList();
		ImVec2 logoSize(155, 72);
		ImVec2 logoPos = ImVec2(Menu.Pos.x + (Menu.WindowSize.x - logoSize.x) * 0.5f, Menu.Pos.y - logoSize.y - 10);
		
		float t = ImGui::GetTime();
		
		// Animasyonlu dönen halka efekti - logo etrafında
		ImVec2 logoCenter = ImVec2(logoPos.x + logoSize.x * 0.5f, logoPos.y + logoSize.y * 0.5f);
		float ringRadius = logoSize.x * 0.45f;
		
		// Dönen nokta efekti
		int dotCount = 8;
		for (int i = 0; i < dotCount; ++i) {
			float angle = (t * 0.8f) + (i * 6.28318f / dotCount);
			float x = logoCenter.x + cosf(angle) * ringRadius;
			float y = logoCenter.y + sinf(angle) * ringRadius * 0.5f; // Elips şeklinde
			
			// Uzaklığa göre alpha
			float alpha = 0.5f + 0.5f * sinf(t * 2.0f + i * 0.8f);
			int alphaInt = (int)(alpha * 120);
			
			dl->AddCircleFilled(ImVec2(x, y), 2.5f, IM_COL32(255, 255, 255, alphaInt), 12);
		}
		
		// Hafif shadow
		dl->AddRectFilled(logoPos + ImVec2(3, 3), logoPos + logoSize + ImVec2(3, 3), IM_COL32(0, 0, 0, 60), 6.0f);
		
		// Logo resmi
		dl->AddImage((ImTextureID)Menu.Logo, logoPos, logoPos + logoSize);
		
		// Animasyonlu border - nefes alan efekt
		float breathe = 0.7f + 0.3f * sinf(t * 1.5f);
		int borderAlpha = (int)(breathe * 140);
		dl->AddRect(logoPos - ImVec2(2, 2), logoPos + logoSize + ImVec2(2, 2), IM_COL32(255, 255, 255, borderAlpha), 6.0f, 0, 1.5f);
	}

	// Footer info
	static float elapsedTime = 0.0f; static int displayedFPS = 0;
	if ((elapsedTime += ImGui::GetIO().DeltaTime) >= 0.3f) {
		displayedFPS = static_cast<int>(ImGui::GetIO().Framerate);
		elapsedTime = 0.0f;
	}

	// Sol alt Discord yazısı
	ImGui::GetWindowDrawList()->AddText(Menu.Pos + ImVec2(15, Menu.WindowSize.y - 20), Menu.PageTextColor, XorString("discord.gg/nevers"));

	// YENİ: Sola kaydırılmış FPS/Versiyon yazısı
	ImGui::GetWindowDrawList()->AddText(Menu.Pos + Menu.WindowSize + ImVec2(-220, -20), Menu.PageTextColor, (XorString("FPS: ") + std::to_string(displayedFPS) + XorString(" | Game Version: ") + Game.Version).c_str());
}

void DrawMenu() {
	static float fadeSpeed = 1.0f;
	if (Menu.CurrentTab != Menu.LastTab) {
		Menu.LastTab = Menu.CurrentTab;
		Menu.TabAlpha = 0.f;
	}
	if (Menu.TabAlpha < 1.0f)
	{
		Menu.TabAlpha += fadeSpeed * ImGui::GetIO().DeltaTime;
		if (Menu.TabAlpha > 1.0f)
			Menu.TabAlpha = 1.0f;
	}

	ImGui::SetNextWindowSize(Menu.WindowSize);
	ImGui::Begin(XorString("Nevers"), nullptr, ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiTableFlags_NoSavedSettings);
	{
		Menu.Pos = ImGui::GetWindowPos();
		Menu.Region = ImGui::GetContentRegionMax();
		Menu.Spacing = ImGui::GetStyle().ItemSpacing;
		Menu.InitialOffsetX = 15.0f;
		DrawBackground();
		DrawTabs();
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, Menu.TabAlpha);
		switch (Menu.CurrentTab) {
		case 0:
			TabAimAssist();
			break;
		case 1:
			TabPlayers();
			break;
		case 2:
			TabVehicles();
			break;
		case 3:
			TabWorld();
			break;
		case 4:
			TabMisc();
			break;
		case 5:
			TabPlayerList();
			break;
		case 6:
			TabSettings();
			break;
		}
		ImGui::PopStyleVar();

	}
	ImGui::End();
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, Menu.TabAlpha);

	if (Menu.CurrentTab == 0) {
		ImGui::SetNextWindowPos(ImVec2(Menu.Pos.x + Menu.WindowSize.x + 10, Menu.Pos.y + 70));
		ImGui::Begin(XorString("Hitbox Select"), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
		{
			CustomImGui::Child(XorString("Hitbox Select"), ImVec2(280, 520), true);
			{
				ImGui::SetCursorPosY(20);
				if (Cheats::AimAssist::SelectedMode == 0) {
					SelectTarget(Cheats::AimAssist::Aimbot::SelectedType);
				}
				else if (Cheats::AimAssist::SelectedMode == 1) {
					SelectTarget(Cheats::AimAssist::Silent::SelectedType);
				}
				else if (Cheats::AimAssist::SelectedMode == 2) {
					SelectTarget(Cheats::AimAssist::Triggerbot::SelectedType);
				}
				ImGui::SetCursorPos(ImVec2(1, 445));
				CustomImGui::RadialButtonSelector(XorString(""), &Cheats::AimAssist::SelectedMode, Cheats::AimAssist::ModesAimAssist, IM_ARRAYSIZE(Cheats::AimAssist::ModesAimAssist));
			}
			CustomImGui::EndChild();
		}
		ImGui::End();
	}

	if (Menu.CurrentTab == 1 && Menu.SubTab2 == 0) {
		ImGui::SetNextWindowPos(ImVec2(Menu.Pos.x + Menu.WindowSize.x + 10, Menu.Pos.y + 70));
		ImGui::Begin(XorString("Preview"), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
		{
			CustomImGui::Child(XorString("Preview"), ImVec2(280, 520), true);
			{
				ImGui::SetCursorPosY(10);
				DrawPreview();
			}
			CustomImGui::EndChild();
		}
		ImGui::End();
	}
	ImGui::PopStyleVar();
}

