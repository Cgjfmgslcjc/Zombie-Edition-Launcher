#pragma once

#include "extdll.h"
#include "util.h"
#include "basemonster.h"

// Shared conversion callbacks for the four custom Zombie Edition human
// entities. These are CBaseMonster-based classes, not the stock Barney,
// Scientist, or Human Grunt NPC classes.
template <int FirstStageDelay, int SourceSkin, int SourceBody,
          int ZombieBody, bool Scientist>
class CZombieHumanConversion : public CBaseMonster
{
protected:
    void SpawnZombieHuman(const char *model, const char *extraModel,
                          float initialHullHeight)
    {
        PRECACHE_MODEL(model);
        if (extraModel && extraModel[0])
            PRECACHE_MODEL(extraModel);
        SET_MODEL(ENT(pev), model);

        UTIL_SetSize(pev, Vector(-16, -16, 0),
                     Vector(16, 16, initialHullHeight));
        pev->solid = SOLID_BBOX;
        pev->movetype = MOVETYPE_STEP;
        pev->effects = 0;
        pev->sequence = 0;
        pev->health = 8.0f;
        pev->max_health = 8.0f;
        m_bloodColor = BLOOD_COLOR_RED;
        pev->deadflag = DEAD_DYING;

        // The original Spawn routines also write this+0x18c = 0. Its member
        // identity is still unresolved and is intentionally not guessed.
    }

    void ResetSourceBodygroups()
    {
        for (int group = 0; group < 4; ++group)
            SetBodygroup(group, 0);
    }

    void SetSourceSkinAndBody()
    {
        pev->skin = SourceSkin;
        if (SourceBody >= 0)
            pev->body = SourceBody;
    }

    void BeginZombieConversion()
    {
        SENTENCEG_PlayRndSz(ENT(pev), "zombify_begin",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        SetThink(&CZombieHumanConversion::Mutate);
        pev->nextthink = gpGlobals->time + static_cast<float>(FirstStageDelay);
    }

public:
    void Mutate()
    {
        UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 36));
        SENTENCEG_PlayRndSz(ENT(pev), "zombify_continues",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        pev->deadflag = DEAD_DEAD;
        pev->movetype = MOVETYPE_NONE;

        // The original writes this+0x18c = 8 here. The field remains
        // unresolved, so no raw offset write is made in the Android port.
        SetThink(&CZombieHumanConversion::CreateZombie);
        pev->nextthink = gpGlobals->time + 30.0f;
    }

    void CreateZombie()
    {
        CBaseEntity *zombie = CBaseEntity::Create(
            "monster_zombie", pev->origin, pev->angles, ENT(pev));
        if (!zombie)
        {
            ALERT(at_error, "[Zombie Edition] Failed to create monster_zombie\n");
            return;
        }

        // CBaseEntity::Create dispatches Spawn before returning. The original
        // DLL writes these values after that call.
        zombie->pev->body = ZombieBody;
        zombie->pev->sequence = 19;
        if (Scientist)
        {
            zombie->pev->effects |= 0x20;
            zombie->pev->framerate = 0.0f;
        }

        // The original Create* callbacks remove the human source entity after
        // the replacement zombie has been configured.
        UTIL_Remove(this);
    }
};
