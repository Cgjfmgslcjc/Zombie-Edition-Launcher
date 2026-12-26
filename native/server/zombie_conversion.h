#pragma once

#include "extdll.h"
#include "util.h"
#include "basemonster.h"
#include "activity.h"

// Shared conversion callbacks for the four custom Zombie Edition human
// entities. These are CBaseMonster-based classes, not the stock Barney,
// Scientist, or Human Grunt NPC classes.
template <int FirstStageDelay, int SourceSkin, int SourceBody,
          int ZombieBody, int Classification, bool Scientist>
class CZombieHumanConversion : public CBaseMonster
{
protected:
    void SpawnZombieHuman(const char *model, const char *extraModel,
                          float initialHullHeight, float initialHealth)
    {
        PRECACHE_MODEL(model);
        if (extraModel && extraModel[0])
            PRECACHE_MODEL(extraModel);
        SET_MODEL(ENT(pev), model);

        UTIL_SetSize(pev, Vector(-16, -16, 0),
                     Vector(16, 16, initialHullHeight));
        pev->solid = SOLID_SLIDEBOX;
        pev->movetype = MOVETYPE_STEP;
        pev->effects = 0;
        pev->sequence = 0;
        pev->health = initialHealth;
        pev->max_health = initialHealth;
        m_bloodColor = BLOOD_COLOR_RED;
        m_Activity = ACT_RESET;
        pev->deadflag = DEAD_DYING;

    }

    void ResetZombieHumanMonsterState()
    {
        m_LastHitGroup = 0;
        m_MonsterState = MONSTERSTATE_NONE;
        m_IdealMonsterState = MONSTERSTATE_NONE;
        InitBoneControllers();
        m_hEnemy = NULL;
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
    // Preserve the original DLL's per-entity relationship classification.
    // Barney and both grunt variants are passive humans; Scientist is CLASS_NONE.
    int Classify() override { return Classification; }

    void Mutate()
    {
        UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 36));
        SENTENCEG_PlayRndSz(ENT(pev), "zombify_continues",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        pev->deadflag = DEAD_DEAD;
        pev->movetype = MOVETYPE_NONE;
        m_Activity = ACT_LEAP;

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
