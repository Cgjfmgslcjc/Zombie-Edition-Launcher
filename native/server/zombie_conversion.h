#pragma once

#include "extdll.h"
#include "util.h"
#include "cbase.h"

// Shared implementation of the four recovered Zombie Edition human NPC
// variants. The Base class supplies the original GoldSrc NPC model/AI setup;
// this layer applies the mod's spawn-time infection and delayed conversion.
template <class Base, int FirstStageDelay, int SourceSkin,
          int SourceBody, int ZombieBody, bool Scientist>
class CZombieHumanConversion : public Base
{
public:
    void Spawn() override
    {
        Base::Spawn();

        this->pev->solid = SOLID_BBOX;
        this->pev->movetype = MOVETYPE_STEP;
        this->pev->effects = 0;
        this->pev->sequence = 0;
        this->pev->health = 8.0f;
        this->pev->max_health = 8.0f;
        this->m_bloodColor = BLOOD_COLOR_RED;
        this->pev->deadflag = DEAD_DYING;
        this->pev->skin = SourceSkin;
        if (SourceBody >= 0)
            this->pev->body = SourceBody;

        SENTENCEG_PlayRndSz(ENT(this->pev), "zombify_begin",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        this->SetThink(&CZombieHumanConversion::Mutate);
        this->pev->nextthink = gpGlobals->time + static_cast<float>(FirstStageDelay);
    }

    void Mutate()
    {
        UTIL_SetSize(this->pev, Vector(-16, -16, 0), Vector(16, 16, 36));
        SENTENCEG_PlayRndSz(ENT(this->pev), "zombify_continues",
                            1.0f, ATTN_NORM, 0, PITCH_NORM);
        this->pev->deadflag = DEAD_DEAD;
        this->pev->movetype = MOVETYPE_NONE;

        // The original also writes this+0x18c = 8. Its class-member meaning
        // has not been resolved, so the port deliberately does not guess.
        this->SetThink(&CZombieHumanConversion::CreateZombie);
        this->pev->nextthink = gpGlobals->time + 30.0f;
    }

    void CreateZombie()
    {
        // CBaseEntity::Create sets owner/origin/angles and DispatchSpawn()s
        // the entity. The original DLL applies body/sequence after this call.
        CBaseEntity *zombie = CBaseEntity::Create(
            "monster_zombie", this->pev->origin, this->pev->angles, ENT(this->pev));
        if (!zombie)
        {
            ALERT(at_error, "[Zombie Edition] Failed to create monster_zombie\n");
            return;
        }

        zombie->pev->body = ZombieBody;
        zombie->pev->sequence = 19;
        if (Scientist)
        {
            zombie->pev->effects |= 0x20;
            zombie->pev->framerate = 0.0f;
        }

        // The original Create* callbacks remove the source NPC after the
        // replacement zombie has been created and configured.
        UTIL_Remove(this);
    }
};
