#include "movieD/adv_menu.h"

// ADV_MENU, movieD's copy: .text 0x29D0-0x33F4 (the thirteen methods, in the
// PS2 order). The bodies are the autosaveD adv_menu.cpp source; this copy is
// built with deferred inlining, so Commit is expanded into every caller, which
// is why most methods are larger here. Definitions are in reverse emission
// order (see docs/language-audit.md). The file name is UNKNOWN; adv_menu.cpp
// follows the other modules.

extern "C" {
extern u8 lbl_80303EC8[]; // pad edge-trigger state (main.dol)

int fn_800A92E0(void* pad, int button, int port); // pad edge query (main.dol)
}

ADV_MENU::ADV_MENU()
{
	mCount = 0;
	mIndex = 0;
	mLoop  = 0;
}

ADV_MENU::~ADV_MENU() { }

void ADV_MENU::Add(int value)
{
	mItems[mCount] = value;
	mCount++;
}

void ADV_MENU::Clr()
{
	mIndex = 0;
	mCount = 0;
}

int ADV_MENU::UpdateUD(int port)
{
	if (port == -1) {
		port = 0;
	}
	if (fn_800A92E0(lbl_80303EC8, 8, port)) {
		mIndex--;
	} else if (fn_800A92E0(lbl_80303EC8, 4, port)) {
		mIndex++;
	}
	Commit();
	if (mIndex == -1) {
		return -1;
	}
	return mItems[mIndex];
}

int ADV_MENU::UpdateUD2()
{
	if (fn_800A92E0(lbl_80303EC8, 8, 0)) {
		mIndex--;
	} else if (fn_800A92E0(lbl_80303EC8, 4, 0)) {
		mIndex++;
	}
	Commit();
	if (fn_800A92E0(lbl_80303EC8, 8, 1)) {
		mIndex--;
	} else if (fn_800A92E0(lbl_80303EC8, 4, 1)) {
		mIndex++;
	}
	Commit();
	if (mIndex == -1) {
		return -1;
	}
	return mItems[mIndex];
}

int ADV_MENU::UpdateLR(int port)
{
	if (port == -1) {
		port = 0;
	}
	if (fn_800A92E0(lbl_80303EC8, 1, port)) {
		mIndex--;
	} else if (fn_800A92E0(lbl_80303EC8, 2, port)) {
		mIndex++;
	}
	Commit();
	if (mIndex == -1) {
		return -1;
	}
	return mItems[mIndex];
}

int ADV_MENU::UpdateQUAD(int port)
{
	if (port == -1) {
		port = 0;
	}
	switch (mIndex) {
		case 0:
			if (fn_800A92E0(lbl_80303EC8, 2, port)) {
				mIndex = 2;
			}
			if (fn_800A92E0(lbl_80303EC8, 4, port)) {
				mIndex = 1;
			}
			break;
		case 1:
			if (fn_800A92E0(lbl_80303EC8, 8, port)) {
				mIndex = 0;
			}
			if (fn_800A92E0(lbl_80303EC8, 2, port)) {
				mIndex = 3;
			}
			break;
		case 2:
			if (fn_800A92E0(lbl_80303EC8, 1, port)) {
				mIndex = 0;
			}
			if (fn_800A92E0(lbl_80303EC8, 4, port)) {
				mIndex = 3;
			}
			break;
		case 3:
			if (fn_800A92E0(lbl_80303EC8, 8, port)) {
				mIndex = 2;
			}
			if (fn_800A92E0(lbl_80303EC8, 1, port)) {
				mIndex = 1;
			}
			break;
	}
	Commit();
	if (mIndex == -1) {
		return -1;
	}
	return mItems[mIndex];
}

#pragma opt_common_subs off
#pragma opt_propagation off
int ADV_MENU::UpdateQUAD2(int col, int rowlen, int port)
{
	u32 x, sign;
	s32 shifted;
	u32 masked;
	s32 idx;
	s32 a;
	s32 b, c, d;
	if (port == -1) {
		port = 0;
	}
	a       = 1;
	b       = 1;
	c       = 1;
	d       = 1;
	idx     = mIndex;
	x       = (u32)(col ^ idx);
	shifted = (s32)x >> 1;
	masked  = x;
	masked &= col;
	sign = (u32)(shifted - (s32)masked) >> 31;
	if (sign != 0) {
		a = 0;
	}
	if (sign == 0) {
		b = 0;
	}
	if (mIndex == 0 || idx == col) {
		c = 0;
	}
	if (idx == col - 1 || idx == col + rowlen - 1) {
		d = 0;
	}
	if (a && fn_800A92E0(lbl_80303EC8, 8, port)) {
		mIndex -= col;
		while (mIndex >= col) {
			mIndex--;
		}
	} else if (b && fn_800A92E0(lbl_80303EC8, 4, port)) {
		mIndex += col;
		while (mIndex < col) {
			mIndex++;
		}
	} else if (c && fn_800A92E0(lbl_80303EC8, 1, port)) {
		mIndex--;
	} else if (d && fn_800A92E0(lbl_80303EC8, 2, port)) {
		mIndex++;
	}
	Commit();
	if (mIndex == -1) {
		return -1;
	}
	return mItems[mIndex];
}
#pragma opt_propagation reset
#pragma opt_common_subs reset

void ADV_MENU::Commit()
{
	if (mLoop != 0) {
		if (mIndex < 0) {
			mIndex = mCount - 1;
		}
		if (mCount > mIndex) {
			return;
		}
		mIndex = 0;
	} else {
		if (mIndex < 0) {
			mIndex = 0;
		}
		if (mCount > mIndex) {
			return;
		}
		mIndex = mCount - 1;
	}
}

void ADV_MENU::Set(int value)
{
	s32* p;
	s32 i;
	for (i = 0, p = mItems; i != mCount; p++, i++) {
		if (value == *p) {
			mIndex = i;
			Commit();
			break;
		}
	}
}

void ADV_MENU::OnLoop()
{
	mLoop = 1;
}

void ADV_MENU::SetSelect(int n)
{
	if (n > 0 && n < 3) {
		mIndex = n;
	}
}
