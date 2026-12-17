#ifndef MOVIED_ADV_MENU_H
#define MOVIED_ADV_MENU_H

#include "types.h"

// ADV_MENU: the menu-cursor helper of the ADV screens. Class and method names
// come from the PS2 symbols (CORROBORATED); the layout is VERIFIED by the
// GameCube accesses. autosaveD has another copy of this source
// (src/autosaveD/adv_menu.cpp).
class ADV_MENU
{
public:
	ADV_MENU();
	~ADV_MENU();

	void SetSelect(int n);
	void OnLoop();
	void Set(int value);
	void Commit();
	int UpdateQUAD2(int col, int rowlen, int port);
	int UpdateQUAD(int port);
	int UpdateLR(int port);
	int UpdateUD2();
	int UpdateUD(int port);
	void Clr();
	void Add(int value);

	/* 0x00 */ s32 mItems[32];
	/* 0x80 */ s32 mCount;
	/* 0x84 */ s32 mIndex;
	/* 0x88 */ s32 mLoop;
}; // 0x8C

#endif
