#pragma once

#include <Windows.h>
#include <Psapi.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include "structs.h"

#define PI 3.14159265359
#define RADTOANGLE(x) x*(180/PI)

DWORD ReadMultilevelPointer(DWORD BaseAddress, std::vector<DWORD> Offsets);
void ChangeBytesOfProcess(DWORD BaseAddress, std::vector<BYTE> NewBytes);
void NopBytesOfProcess(DWORD BaseAddress, SIZE_T Length);
DWORD FindSignature(DWORD BaseAddress, DWORD Size, std::vector<BYTE> Signature);
void DetourHook(DWORD BaseAddress, DWORD Length, DWORD HookFunction);
DWORD TrampolineHook(DWORD BaseAddress, DWORD Length, DWORD HookFunction);
bool WorldToScreen(Vector3 WorldPosition, Vector2* Screen, float MVPMatrix[16], Vector2 WindowSize);
Vector3 AimAngles(Vector3 Start, Vector3 End);
CharacterClass* GetClosestPlayer(CharacterClass* BasePlayer, std::vector<CharacterClass*> Playerlist);
