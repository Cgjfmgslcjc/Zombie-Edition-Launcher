#include "extdll.h"
#include "cbase.h"
#include "barney.h"
#include "scientist.h"
#include "zombie_conversion.h"

class CZombieBarney
    : public CZombieHumanConversion<CBarney, 5, 1, -1, 1, false>
{
};

class CZombieScientist
    : public CZombieHumanConversion<CScientist, 3, 2, 4, 0, true>
{
};

LINK_ENTITY_TO_CLASS(monster_zombie_barney, CZombieBarney);
LINK_ENTITY_TO_CLASS(monster_zombie_scientist, CZombieScientist);
