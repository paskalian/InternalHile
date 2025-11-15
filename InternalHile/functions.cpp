#include "functions.h"

DWORD ReadMultilevelPointer(DWORD BaseAddress, std::vector<DWORD> Offsets)
{
	DWORD Buffer = BaseAddress;
	DWORD Read = *((DWORD*)Buffer);

	for (unsigned int i = 0; i < Offsets.size() - 1; i++)
		Read = *((DWORD*)(Read + Offsets.at(i)));

	Read = Read + Offsets.at(Offsets.size() - 1);

	return Read;
}

void ChangeBytesOfProcess(DWORD BaseAddress, std::vector<BYTE> NewBytes)
{
	DWORD OldProtect = 0;
	if (VirtualProtect((LPVOID)BaseAddress, NewBytes.size(), PAGE_EXECUTE_READWRITE, &OldProtect))
	{
		memcpy((void*)BaseAddress, &NewBytes.at(0), NewBytes.size());
		VirtualProtect((LPVOID)BaseAddress, NewBytes.size(), OldProtect, &OldProtect);
	}
}

void NopBytesOfProcess(DWORD BaseAddress, SIZE_T Length)
{
	DWORD OldProtect = 0;
	VirtualProtect((LPVOID)BaseAddress, Length, PAGE_EXECUTE_READWRITE, &OldProtect);
	memset((void*)BaseAddress, 0x90, Length);
	VirtualProtect((LPVOID)BaseAddress, Length, OldProtect, &OldProtect);
}

DWORD FindSignature(DWORD BaseAddress, DWORD Size, std::vector<BYTE> Signature)
{
	DWORD OldProtect = 0;
	BYTE Buffer = 0;

	for (unsigned int i = 0; i < Size; i++)
	{
		for (unsigned int j = 0; j < Signature.size(); j++)
		{
			VirtualProtect((LPVOID)(BaseAddress + i + j), sizeof(BYTE), PAGE_EXECUTE_READWRITE, &OldProtect);
			Buffer = *(BYTE*)(BaseAddress + i + j);
			VirtualProtect((LPVOID)(BaseAddress + i + j), sizeof(BYTE), OldProtect, &OldProtect);
			if (Buffer == Signature[j] || Signature[j] == 0x0)
			{
				if (j == Signature.size() - 1)
					return BaseAddress + i;

				continue;
			}
			break;
		}
	}

	return 0;
}

void DetourHook(DWORD BaseAddress, DWORD Length, DWORD HookFunction)
{
	std::vector<BYTE> JmpBytes = { 0xE9, 0x0, 0x0, 0x0, 0x0 };

	DWORD Offset = HookFunction - (BaseAddress + 5);
	memcpy(&JmpBytes.at(1), &Offset, sizeof(DWORD));

	DWORD OldProtect = 0;
	VirtualProtect((void*)BaseAddress, Length, PAGE_EXECUTE_READWRITE, &OldProtect);
	memcpy((void*)BaseAddress, &JmpBytes.at(0), JmpBytes.size());
	VirtualProtect((void*)BaseAddress, Length, OldProtect, &OldProtect);
}

DWORD TrampolineHook(DWORD BaseAddress, DWORD Length, DWORD HookFunction)
{
	std::vector<BYTE> StolenBytes(Length);
	memcpy(&StolenBytes.at(0), (void*)BaseAddress, Length);

	DetourHook(BaseAddress, Length, HookFunction);

	DWORD GatewayAddr = (DWORD)VirtualAlloc(NULL, Length, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
	if (GatewayAddr)
	{
		memcpy((void*)GatewayAddr, &StolenBytes.at(0), StolenBytes.size());

		std::vector<BYTE> JmpBytes = { 0xE9, 0x0, 0x0, 0x0, 0x0 };

		DWORD Offset = (BaseAddress + Length) - (GatewayAddr + StolenBytes.size() + 5);
		memcpy(&JmpBytes.at(1), &Offset, sizeof(DWORD));

		memcpy((void*)(GatewayAddr + StolenBytes.size()), &JmpBytes.at(0), JmpBytes.size());

		return GatewayAddr;
	}

	return 0;
}

bool WorldToScreen(Vector3 WorldPosition, Vector2* Screen, float MVPMatrix[16], Vector2 WindowSize)
{
	Vector4 ClipCoordinates = {};
	ClipCoordinates.x = WorldPosition.x * MVPMatrix[0] + WorldPosition.y * MVPMatrix[4] + WorldPosition.z * MVPMatrix[8] + MVPMatrix[12];
	ClipCoordinates.y = WorldPosition.x * MVPMatrix[1] + WorldPosition.y * MVPMatrix[5] + WorldPosition.z * MVPMatrix[9] + MVPMatrix[13];
	ClipCoordinates.z = WorldPosition.x * MVPMatrix[2] + WorldPosition.y * MVPMatrix[6] + WorldPosition.z * MVPMatrix[10] + MVPMatrix[14];
	ClipCoordinates.w = WorldPosition.x * MVPMatrix[3] + WorldPosition.y * MVPMatrix[7] + WorldPosition.z * MVPMatrix[11] + MVPMatrix[15];

	if (ClipCoordinates.w < 0.1f)
		return false;

	Vector3 NDC = {};
	NDC.x = ClipCoordinates.x / ClipCoordinates.w;
	NDC.y = ClipCoordinates.y / ClipCoordinates.w;
	NDC.z = ClipCoordinates.z / ClipCoordinates.w;

	Screen->x = (WindowSize.x / 2 * NDC.x) + (NDC.x + WindowSize.x / 2);
	Screen->y = -(WindowSize.y / 2 * NDC.y) + (NDC.y + WindowSize.y / 2);
	return true;
}

Vector3 AimAngles(Vector3 Start, Vector3 End)
{
	float DistX = End.x - Start.x;
	float DistY = End.y - Start.y;
	float DistZ = End.z - Start.z;

	Vector3 Angle = {};
	Angle.x = RADTOANGLE(-atan2f(DistX, DistY)) + 180.f;
	Angle.y = RADTOANGLE(asinf(DistZ / Start.DistTo(End)));

	return Angle;
}

CharacterClass* GetClosestPlayer(CharacterClass* BasePlayer, std::vector<CharacterClass*> Playerlist)
{
	Vector3 Position = BasePlayer->Position;

	CharacterClass* ClosestPlayer = 0;
	float Distance = 1000000.f;
	for (auto& Player : Playerlist)
	{
		if (Player->Health <= 0 || Player == BasePlayer)
			continue;

		float NewDistance = Position.DistTo(Player->Position);
		if (NewDistance < Distance)
		{
			Distance = NewDistance;
			ClosestPlayer = Player;
		}
	}
	
	return ClosestPlayer;
}