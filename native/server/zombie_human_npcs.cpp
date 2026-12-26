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
        SpawnZombieHuman("models/barney.mdl", "models/barney_helmet.mdl", 72.0f, gSkillData.barneyHealth);
        SetBodygroup(1, 1);
        SetSourceSkinAndBody();
        // Original Spawn calls a separate Barney-helmet entity helper here.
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
        // Original Spawn also clears three class fields, performs model-attachment
        // initialization, and assigns an EHANDLE at this+0x100; not all of
        // those helper effects are reproduced yet.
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
        ResetZombieHumanMonsterState();
        SetBodygroup(1, 5);
        SetBodygroup(1, 2);
        SetBodygroup(2, 2);
        SetSourceSkinAndBody();
        // Original Spawn also performs class-field and model-attachment initialization.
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
        // Original Spawn also performs model-attachment initialization and assigns
        // an EHANDLE at this+0x100; those helper effects are not yet mapped.
        BeginZombieConversion();
    }
};

LINK_ENTITY_TO_CLASS(monster_zombie_barney, CZombieBarney);
LINK_ENTITY_TO_CLASS(monster_zombie_grunt1, CZombieGrunt1);
LINK_ENTITY_TO_CLASS(monster_zombie_grunt2, CZombieGrunt2);
LINK_ENTITY_TO_CLASS(monster_zombie_scientist, CZombieScientist);
