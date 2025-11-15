#pragma once
#include <cstdint>

struct Vector4
{
	float x, y, z, w;
};

struct Vector3
{
	float x, y, z;

	float DistTo(Vector3& End) { return sqrt(pow((End.x - this->x), 2) + pow((End.y - this->y), 2) + pow((End.z - this->z), 2)); }
};

struct Vector2
{
	float x, y;
};

// Created with ReClass.NET 1.2 by KN4CK3R

class CharacterClass
{
public:
	char pad_0000[4]; //0x0000
	Vector3 Head; //0x0004
	char pad_0010[24]; //0x0010
	Vector3 Position; //0x0028
	Vector3 ViewAngles; //0x0034
	char pad_0040[172]; //0x0040
	int32_t Health; //0x00EC
	uint32_t Armor; //0x00F0
	char pad_00F4[20]; //0x00F4
	uint32_t PistolBackup; //0x0108
	char pad_010C[16]; //0x010C
	uint32_t RifleBackup; //0x011C
	char pad_0120[12]; //0x0120
	uint32_t PistolAmmo; //0x012C
	char pad_0130[16]; //0x0130
	uint32_t RifleAmmo; //0x0140
	uint32_t GrenadeAmmo; //0x0144
	char pad_0148[4]; //0x0148
	uint32_t KnifeWaitTime; //0x014C
	uint32_t PistolWaitTime; //0x0150
	char pad_0154[16]; //0x0154
	uint32_t RifleWaitTime; //0x0164
	uint32_t GrenadeWaitTime; //0x0168
	char pad_016C[152]; //0x016C
	bool IsAttacking; //0x0204
	char Name[16]; //0x0205
	char pad_0215[331]; //0x0215
	void* PastWeaponPtr; //0x0360
	class WeaponClass* HeldWeaponPtr; //0x0364
	void* HeldWeaponPtr2; //0x0368
	char pad_036C[612]; //0x036C
}; //Size: 0x05D0



class WeaponClass
{
public:
	char pad_0000[12]; //0x0000
	char* WeaponName; //0x000C
	char pad_0010[52]; //0x0010
}; //Size: 0x0044