#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "basemonster.h"
#include "zombie_conversion.h"

class CZombieBarney
    : public CZombieHumanConversion<5, 1, -1, 1, CLASS_HUMAN_PASSIVE, false>
{
public:
    void Spawn() override
    {
        SpawnZombieHuman("models/barney.mdl", "models/barney_helmet.mdl", 72.0f, 8.0f);
        SetBodygroup(1, 1);
        SetBodygroup(2, 2);
        SetSourceSkinAndBody();
        BeginZombieConversion();
    }
};

class CZombieGrunt1
    : public CZombieHumanConversion<1, 2, -1, 2, CLASS_HUMAN_PASSIVE, false>
{
public:
    void Spawn() override
    {
        SpawnZombieHuman("models/hgrunt.mdl", nullptr, 72.0f, 8.0f);
        ResetZombieHumanMonsterState();
        SetBodygroup(1, 4);
        SetBodygroup(2, 2);
        SetSourceSkinAndBody();
        // The original Spawn resets monster state, initializes bone controllers,
        // and clears the enemy handle; the helper mirrors those operations.
        BeginZombieConversion();
    }
};

class CZombieGrunt2
    : public CZombieHumanConversion<1, 2, -1, 3, CLASS_HUMAN_PASSIVE, false>
{
public:
    void Spawn() override
    {
        SpawnZombieHuman("models/hgrunt.mdl", nullptr, 36.0f, 8.0f);
        SetBodygroup(1, 5);
        SetBodygroup(1, 2);
        SetBodygroup(2, 2);
        SetSourceSkinAndBody();
        // The original Grunt2 Spawn does not run the Grunt1/Scientist state-reset helpers.
        BeginZombieConversion();
    }
};

class CZombieScientist
    : public CZombieHumanConversion<3, 2, 4, 0, CLASS_NONE, true>
{
public:
    void Spawn() override
    {
        SpawnZombieHuman("models/scientist.mdl", nullptr, 72.0f, 8.0f);
        ResetZombieHumanMonsterState();
        SetSourceSkinAndBody();
        // The original Spawn resets monster state, initializes bone controllers,
        // and clears the enemy handle; the helper mirrors those operations.
        BeginZombieConversion();
    }
};

LINK_ENTITY_TO_CLASS(monster_zombie_barney, CZombieBarney);
LINK_ENTITY_TO_CLASS(monster_zombie_grunt1, CZombieGrunt1);
LINK_ENTITY_TO_CLASS(monster_zombie_grunt2, CZombieGrunt2);
LINK_ENTITY_TO_CLASS(monster_zombie_scientist, CZombieScientist);
