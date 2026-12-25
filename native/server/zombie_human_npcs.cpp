#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "barney.h"
#include "scientist.h"
#include "zombie_conversion.h"

class CZombieBarney : public CBarney
{
public:
    void Killed(entvars_t *attacker, int gib) override
    {
        pev->takedamage = DAMAGE_NO;
        SetUse(NULL);
        ZombiePort_ConvertBarney(ENT(pev));
    }
};

class CZombieScientist : public CScientist
{
public:
    void Killed(entvars_t *attacker, int gib) override
    {
        pev->takedamage = DAMAGE_NO;
        SetUse(NULL);
        ZombiePort_ConvertScientist(ENT(pev));
    }
};

LINK_ENTITY_TO_CLASS(monster_zombie_barney, CZombieBarney);
LINK_ENTITY_TO_CLASS(monster_zombie_scientist, CZombieScientist);
