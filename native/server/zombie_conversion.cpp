#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "zombie_conversion.h"

namespace
{
class CZombieConversionController : public CBaseEntity
{
public:
    void Spawn() override
    {
        pev->movetype = MOVETYPE_NONE;
        pev->solid = SOLID_NOT;
        edict_t *source = pev->owner;
        if (FNullEnt(source))
        {
            UTIL_Remove(this);
            return;
        }
        source->v.deadflag = 1;
        source->v.skin = pev->iuser1;
        SENTENCEG_PlayRndSz(source, "zombify_begin", 1.0f, ATTN_NORM, 0, PITCH_NORM);
        SetThink(&CZombieConversionController::Mutate);
        pev->nextthink = gpGlobals->time + pev->fuser1;
    }

    void Mutate()
    {
        CBaseEntity *source = CBaseEntity::Instance(pev->owner);
        if (!source)
        {
            UTIL_Remove(this);
            return;
        }
        UTIL_SetSize(source->pev, Vector(-16, -16, 0), Vector(16, 16, 36));
        SENTENCEG_PlayRndSz(ENT(source->pev), "zombify_continues",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        source->pev->deadflag = DEAD_DEAD;
        source->pev->movetype = MOVETYPE_NONE;
        SetThink(&CZombieConversionController::CreateZombie);
        pev->nextthink = gpGlobals->time + 30.0f;
    }

    void CreateZombie()
    {
        CBaseEntity *source = CBaseEntity::Instance(pev->owner);
        if (!source)
        {
            UTIL_Remove(this);
            return;
        }
        edict_t *zombie = CREATE_NAMED_ENTITY(MAKE_STRING("monster_zombie"));
        if (FNullEnt(zombie))
        {
            ALERT(at_error, "[Zombie Edition] Failed to create monster_zombie\n");
            UTIL_Remove(this);
            return;
        }
        zombie->v.origin = source->pev->origin;
        zombie->v.angles = source->pev->angles;
        // The original Create* routines pass the source entity's containing
        // edict to their shared entity-creation helper.
        zombie->v.owner = ENT(source->pev);
        zombie->v.body = pev->iuser2;
        zombie->v.sequence = 19;
        if (pev->iuser3 != 0)
        {
            zombie->v.effects |= 0x20;
            zombie->v.framerate = 0.0f;
        }
        DispatchSpawn(zombie);
        UTIL_Remove(this);
    }
};
LINK_ENTITY_TO_CLASS(zombie_conversion_controller, CZombieConversionController);
}

bool ZombiePort_BeginConversion(edict_t *source, float firstStageDelay,
                                int sourceSkinMarker, int zombieBody)
{
    if (FNullEnt(source) || firstStageDelay < 0.0f ||
        sourceSkinMarker < 0 || zombieBody < 0 || zombieBody > 3)
        return false;
    edict_t *controller = CREATE_NAMED_ENTITY(MAKE_STRING("zombie_conversion_controller"));
    if (FNullEnt(controller))
        return false;
    controller->v.owner = source;
    controller->v.fuser1 = firstStageDelay;
    controller->v.iuser1 = sourceSkinMarker;
    controller->v.iuser2 = zombieBody;
    controller->v.iuser3 = (zombieBody == 0) ? 1 : 0;
    DispatchSpawn(controller);
    return true;
}

void ZombiePort_ConvertBarney(edict_t *source)
{
    ZombiePort_BeginConversion(source, 15.0f, 1, 1);
}
void ZombiePort_ConvertGrunt1(edict_t *source)
{
    ZombiePort_BeginConversion(source, 1.0f, 2, 2);
}
void ZombiePort_ConvertGrunt2(edict_t *source)
{
    ZombiePort_BeginConversion(source, 1.0f, 2, 3);
}
void ZombiePort_ConvertScientist(edict_t *source)
{
    ZombiePort_BeginConversion(source, 3.0f, 4, 0);
}
