#include "functions.h"
#include "structs.h"

#pragma comment(lib, "OpenGL32.lib")
#include <gl/GL.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_opengl3.h"

DWORD MainFuncAfterJmpAddr = 0;
DWORD g_ModuleBaseAddr = 0;
DWORD g_ModuleSize = 0;
DWORD g_AmmoDecrAddr = 0;

CharacterClass** g_LocalPlayerPtr = 0;

typedef CharacterClass* (__cdecl* tGetHitPlayer)(CharacterClass* Shooter, DWORD* ZeroPtr, DWORD* ZeroPtr2, DWORD One);
tGetHitPlayer GetHitPlayer;

Vector3* g_TraceEnd = 0;

bool g_bESP = false;
bool g_bSnaplines = false;
bool g_bName = false;
bool g_bHealthbar = false;
bool g_bAimbot = false;
bool g_bNoRecoil = false;
bool g_bInfiniteHealth = false;
bool g_bInfiniteAmmo = false;
bool g_bTriggerbot = false;
Vector3 g_SavedTeleportPos = {};

std::vector<CharacterClass*> g_Playerlist;
void AddPlayerToPlayerlist(CharacterClass* FoundPlayer)
{
	bool Playerfound = false;
	for (unsigned int i = 0; i < g_Playerlist.size(); i++)
	{
		if (g_Playerlist[i] == FoundPlayer)
		{
			Playerfound = true;
			break;
		}
	}

	if (!Playerfound)
		g_Playerlist.push_back(FoundPlayer);
}

CharacterClass* g_TempPlayer = 0;
__declspec(naked) void PlayerlistWrapper()
{
	__asm
	{
		pushad
		pushfd
		mov g_TempPlayer, edi
	}

	AddPlayerToPlayerlist(g_TempPlayer);

	__asm
	{
		popfd
		popad
		movss[esp + 0x34], xmm5
		jmp[MainFuncAfterJmpAddr]
	}
}

void (__stdcall *wglSwapBffGateway)(HDC hdc);
void __stdcall SwapBuffersHook(HDC hdc)
{
	static bool Initialized = false;
	if (!Initialized) {
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();

		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

		ImGui::StyleColorsDark();

		ImGui_ImplOpenGL3_Init("#version 330");
		Initialized = true;
	}

	ImGuiIO& io = ImGui::GetIO();

	GLint Viewport[4];
	glGetIntegerv(GL_VIEWPORT, Viewport);
	io.DisplaySize = ImVec2((float)Viewport[2], (float)Viewport[3]);

	ImGui_ImplOpenGL3_NewFrame();
	ImGui::NewFrame();

	ImDrawList* FgDrawList = ImGui::GetForegroundDrawList();
	ImVec2 Position = ImGui::GetMainViewport()->Pos;

	static DWORD MVPMatrixAddr = g_ModuleBaseAddr + 0x17DFD0;

	Vector2 ScreenPosition = {};
	Vector2 WindowSize = { (float)Viewport[2], (float)Viewport[3] };

	static ImColor Black = ImColor(0, 0, 0);
	static ImColor Red = ImColor(255, 0, 0);
	static ImColor Green = ImColor(0, 255, 0);

	if (GetAsyncKeyState(VK_F1) & 1)
		g_bESP = !g_bESP;

	if (GetAsyncKeyState(VK_F2) & 1)
		g_bSnaplines = !g_bSnaplines;

	if (GetAsyncKeyState(VK_F3) & 1)
		g_bName = !g_bName;

	if (GetAsyncKeyState(VK_F4) & 1)
		g_bHealthbar = !g_bHealthbar;

	if (GetAsyncKeyState(VK_F5) & 1)
		g_bAimbot = !g_bAimbot;

	if (GetAsyncKeyState(VK_F6) & 1)
		g_bNoRecoil = !g_bNoRecoil;

	if (GetAsyncKeyState(VK_F7) & 1)
		g_bInfiniteHealth = !g_bInfiniteHealth;

	if (GetAsyncKeyState(VK_F8) & 1)
		g_bInfiniteAmmo = !g_bInfiniteAmmo;

	if (GetAsyncKeyState(VK_F9) & 1)
		g_bTriggerbot = !g_bTriggerbot;

	CharacterClass* LocalPlayer = *g_LocalPlayerPtr;
	if (LocalPlayer)
	{
		if (GetAsyncKeyState(0x46))
		{
			g_SavedTeleportPos = LocalPlayer->Position;
		}

		if (GetAsyncKeyState(0x47))
		{
			LocalPlayer->Position = g_SavedTeleportPos;
		}

		if (g_bESP)
		{
			for (auto& Player : g_Playerlist)
			{
				if (Player->Health <= 0 || Player == *g_LocalPlayerPtr)
					continue;

				Vector3 PlayerWorldPos = Player->Position;
				Vector3 PlayerHeadPos = Player->Head;
				PlayerHeadPos.z += .5f;


				// Bounding box esp
				Vector3 BoundingBoxPositions[8] = {};
				Vector2 BoundingBoxScreenPositions[8] = {};
				BoundingBoxPositions[0] = { PlayerWorldPos.x - 1.f, PlayerWorldPos.y - 1.f, PlayerWorldPos.z };
				BoundingBoxPositions[1] = { PlayerWorldPos.x - 1.f, PlayerWorldPos.y + 1.f, PlayerWorldPos.z };
				BoundingBoxPositions[2] = { PlayerWorldPos.x + 1.f, PlayerWorldPos.y - 1.f, PlayerWorldPos.z };
				BoundingBoxPositions[3] = { PlayerWorldPos.x + 1.f, PlayerWorldPos.y + 1.f, PlayerWorldPos.z };
				BoundingBoxPositions[4] = { PlayerHeadPos.x - 1.f, PlayerHeadPos.y - 1.f, PlayerHeadPos.z };
				BoundingBoxPositions[5] = { PlayerHeadPos.x - 1.f, PlayerHeadPos.y + 1.f, PlayerHeadPos.z };
				BoundingBoxPositions[6] = { PlayerHeadPos.x + 1.f, PlayerHeadPos.y - 1.f, PlayerHeadPos.z };
				BoundingBoxPositions[7] = { PlayerHeadPos.x + 1.f, PlayerHeadPos.y + 1.f, PlayerHeadPos.z };

				bool Skip = false;
				for (unsigned int i = 0; i < 8; i++)
				{
					if (!WorldToScreen(BoundingBoxPositions[i], &BoundingBoxScreenPositions[i], (float*)MVPMatrixAddr, WindowSize))
					{
						Skip = true;
					}
				}

				if (Skip)
					continue;

				ImVec2 Min = { 100000.f, 100000.f };
				ImVec2 Max = { -100000.f, -100000.f };

				for (unsigned int i = 0; i < 4; i++)
				{
					Vector2 CurLowerScreenPos = BoundingBoxScreenPositions[i];
					if (CurLowerScreenPos.x < Min.x)
						Min.x = CurLowerScreenPos.x;

					if (CurLowerScreenPos.y < Min.y)
						Min.y = CurLowerScreenPos.y;


					Vector2 CurUpperScreenPos = BoundingBoxScreenPositions[i + 4];
					if (CurUpperScreenPos.x > Max.x)
						Max.x = CurUpperScreenPos.x;

					if (CurUpperScreenPos.y > Max.y)
						Max.y = CurUpperScreenPos.y;
				}

				FgDrawList->AddRect(Min, Max, Green);


				// Snaplines
				if (g_bSnaplines)
				{
					Vector2 PlayerScreenPos = {};
					if (WorldToScreen(PlayerWorldPos, &PlayerScreenPos, (float*)MVPMatrixAddr, WindowSize))
					{
						FgDrawList->AddLine(ImVec2(WindowSize.x / 2, WindowSize.y), ImVec2(Min.x + ((Max.x - Min.x) / 2), Min.y), Green);
					}
				}

				if (g_bName)
				{
					// Name
					FgDrawList->AddText(ImVec2(Min.x, Max.y - 20.f), Green, Player->Name);
				}

				if (g_bHealthbar)
				{
					DWORD Health = Player->Health;
					float Distance = (Max.x - 1) - (Min.x + 1);

					Distance = Health * (Distance / 100);

					// Healthbar
					FgDrawList->AddRectFilled(ImVec2(Min.x, Min.y + 10.f), ImVec2(Max.x, Min.y + 20.f), Black);
					FgDrawList->AddRectFilled(ImVec2(Min.x + 1, Min.y + 11.f), ImVec2(Min.x + 1 + Distance, Min.y + 19.f), Red);
				}
			}
		}

		static bool TriggerbotCancelOnce = true;
		if (g_bAimbot)
		{
			CharacterClass* ClosestPlayer = GetClosestPlayer(*g_LocalPlayerPtr, g_Playerlist);
			if (ClosestPlayer)
			{
				Vector3 NewAngles = AimAngles((*g_LocalPlayerPtr)->Head, ClosestPlayer->Head);
				(*g_LocalPlayerPtr)->ViewAngles = NewAngles;
			}

			DWORD TraceStartAddr = (DWORD)&LocalPlayer->Head;
			DWORD Zero = 0;
			DWORD ZeroAddr = (DWORD)&Zero;

			CharacterClass* HitResult = 0;
			__asm
			{
				mov ecx, TraceStartAddr
				mov edx, g_TraceEnd
				push 1
				push ZeroAddr
				push ZeroAddr
				push LocalPlayer
				call GetHitPlayer
				add esp, 0x10
				mov HitResult, eax
			}

			if (HitResult && g_bTriggerbot)
			{
				LocalPlayer->IsAttacking = true;
				TriggerbotCancelOnce = true;
			}
			else
			{
				if (TriggerbotCancelOnce)
				{
					LocalPlayer->IsAttacking = false;
					TriggerbotCancelOnce = false;
				}
			}
		}

		if (g_bNoRecoil)
			ChangeBytesOfProcess(g_ModuleBaseAddr + 0xC738A, { 0x83, 0xC4, 0x08 });
		else
			ChangeBytesOfProcess(g_ModuleBaseAddr + 0xC738A, { 0xFF, 0x50, 0x14 });


		if (g_bInfiniteAmmo)
			NopBytesOfProcess(g_AmmoDecrAddr, 2);
		else
			ChangeBytesOfProcess(g_AmmoDecrAddr, { 0xFF, 0x08 });


		static bool RevertHealthOnce = true;
		if (g_bInfiniteHealth)
		{
			LocalPlayer->Health = 1000;
			RevertHealthOnce = true;
		}
		else if (RevertHealthOnce)
		{
			LocalPlayer->Health = 100;
			RevertHealthOnce = false;
		}

		FgDrawList->AddText(ImVec2(10, 100), g_bESP ? Green : Red, "[F1] ESP");
		FgDrawList->AddText(ImVec2(10, 110), g_bSnaplines ? Green : Red, "[F2] Snaplines");
		FgDrawList->AddText(ImVec2(10, 120), g_bName ? Green : Red, "[F3] Name");
		FgDrawList->AddText(ImVec2(10, 130), g_bHealthbar ? Green : Red, "[F4] Healthbar");
		FgDrawList->AddText(ImVec2(10, 140), g_bAimbot ? Green : Red, "[F5] Aimbot");
		FgDrawList->AddText(ImVec2(10, 150), g_bNoRecoil ? Green : Red, "[F6] No Recoil");
		FgDrawList->AddText(ImVec2(10, 160), g_bInfiniteHealth ? Green : Red, "[F7] Infinite Health");
		FgDrawList->AddText(ImVec2(10, 170), g_bInfiniteAmmo ? Green : Red, "[F8] Infinite Ammo");
		FgDrawList->AddText(ImVec2(10, 180), g_bTriggerbot ? Green : Red, "[F9] Triggerbot");

		std::string SavePositionString = "[F] Save position";
		SavePositionString.append("[X:");
		SavePositionString.append(std::to_string(g_SavedTeleportPos.x));
		SavePositionString.append(", Y:");
		SavePositionString.append(std::to_string(g_SavedTeleportPos.y));
		SavePositionString.append(", Z:");
		SavePositionString.append(std::to_string(g_SavedTeleportPos.z));
		SavePositionString.append("]");

		FgDrawList->AddText(ImVec2(10, 190), Green, SavePositionString.c_str());
		FgDrawList->AddText(ImVec2(10, 200), Green, "[G] Teleport to saved position");
	}


	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

	return wglSwapBffGateway(hdc);
}

void Main(HMODULE hModule)
{
	AllocConsole();

	FILE* Dummy;
	freopen_s(&Dummy, "CONIN$", "r", stdin);
	freopen_s(&Dummy, "CONOUT$", "w", stdout);

	g_ModuleBaseAddr = (DWORD)GetModuleHandleA("ac_client.exe");

	MODULEINFO ModInfo = {};
	GetModuleInformation(GetCurrentProcess(), (HMODULE)g_ModuleBaseAddr, &ModInfo, sizeof(MODULEINFO));

	g_AmmoDecrAddr = FindSignature(g_ModuleBaseAddr, ModInfo.SizeOfImage, { 0xFF, 0x08, 0x8D, 0x44 });

	MainFuncAfterJmpAddr = g_ModuleBaseAddr + 0xCA86F;
	DetourHook(g_ModuleBaseAddr + 0xCA869, 6, (DWORD)PlayerlistWrapper);

	g_LocalPlayerPtr = (CharacterClass**)(g_ModuleBaseAddr + 0x0017E0A8);
	GetHitPlayer = (tGetHitPlayer)(g_ModuleBaseAddr + 0xCA250);
	g_TraceEnd = (Vector3*)(g_ModuleBaseAddr + 0x192064);

	HMODULE OpenGlModule = GetModuleHandleA("opengl32.dll");
	if (OpenGlModule)
	{
		DWORD wglSwapBuffersAddr = (DWORD)GetProcAddress(OpenGlModule, "wglSwapBuffers");
		wglSwapBffGateway = (void(__stdcall*)(HDC hdc))TrampolineHook(wglSwapBuffersAddr, 5, (DWORD)SwapBuffersHook);
	}

	while (true)
	{

	}

	fclose(Dummy);
	FreeConsole();
	FreeLibraryAndExitThread(hModule, 0);
}

BOOL APIENTRY DllMain(HMODULE hModule,DWORD Reason,LPVOID lpReserved)
{
    switch (Reason)
    {
    case DLL_PROCESS_ATTACH:
    {
        HANDLE hThread = CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)Main, hModule, NULL, NULL);
        if (hThread)
            CloseHandle(hThread);
    }
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

