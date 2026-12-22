#include "types.h"

struct RpClump;
struct RpHAnimHierarchy;

class HAnimClass
{
public:
	RpHAnimHierarchy* GetHierarchy(RpClump*);
};

extern HAnimClass HAnim;

extern "C" {
void fn_8013F448(RpHAnimHierarchy*);

void fn_16_4D850(RpClump* arg0)
{
	RpHAnimHierarchy* p;

	p = HAnim.GetHierarchy(arg0);
	if (p != NULL) {
		fn_8013F448(p);
	}
}
}
