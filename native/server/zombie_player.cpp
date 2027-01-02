#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "items.h"
#include "skill.h"
#include "zombie_player.h"

#include <string.h>

namespace
{
const char *const g_CrabClawHitSounds[] =
{
    "zombie/claw_strike1.wav",
    "zombie/claw_strike2.wav",
    "zombie/claw_strike3.wav"
};
const char *const g_CrabClawMissSounds[] =
{
    "zombie/claw_miss1.wav",
    "zombie/claw_miss2.wav"
};
const char *const g_HeadCrabAttackSounds[] =
{
    "headcrab/hc_attack1.wav",
    "headcrab/hc_attack2.wav",
    "headcrab/hc_attack3.wav"
};

constexpr int ZOMBIE_SPAWN_HEADCRAB = 32;
constexpr int WEAPON_ZOMBIE_CRAB_SUIT = 0x40000000;

bool IsHeadcrabWeapon(const char *classname)
{
    return classname &&
        (!strcmp(classname, "weapon_claws") ||
         !strcmp(classname, "weapon_hclaws"));
}

int ZombieClassForHost(const CBaseEntity *host)
{
    if (!host || !host->pev)
        return 0;

    const char *classname = STRING(host->pev->classname);
    if (!strcmp(classname, "monster_scientist"))
        return 0;
    if (!strcmp(classname, "monster_barney"))
        return 1;
    if (!strcmp(classname, "monster_human_grunt"))
        return host->pev->body != 0 ? 2 : 3;

    return -1;
}

void ApplyInfectedPlayerClass(CZombiePlayer *player, int zombieClass)
{
    player->m_iZombieClass = zombieClass;

    float maxHealth = 30.0f;
    float maxSpeed = 80.0f;
    float viewHeight = 28.0f;

    if (zombieClass == 1)
    {
        maxHealth = 40.0f;
        maxSpeed = 100.0f;
    }
    else if (zombieClass == 2)
    {
        maxHealth = 25.0f;
        maxSpeed = 60.0f;
        viewHeight = 14.0f;
    }
    else if (zombieClass == 3)
    {
        maxHealth = 30.0f;
        maxSpeed = 80.0f;
    }

    player->pev->max_health = maxHealth;
    player->pev->health = Q_min(
        static_cast<float>(player->m_iOldHealth), maxHealth);
    player->pev->maxspeed = maxSpeed;
    player->pev->view_ofs.z = viewHeight;
    player->pev->flags &= ~FL_DUCKING;
    player->pev->gravity = 1.0f;
    player->m_bIsHeadCrabNow = FALSE;
    player->m_bClaws = FALSE;
    player->SetTouch(NULL);

    // The original HClawsTouch removes the headcrab weapon set and leaves
    // the newly infected player with the zombie claw weapon.
    player->RemoveAllItems(TRUE);
    player->pev->weapons |= WEAPON_ZOMBIE_CRAB_SUIT;
    player->GiveNamedItem("weapon_claws");
}

bool IsValidParasiteTarget(CZombiePlayer *player, CBaseEntity *target)
{
    return player && target && target->pev &&
        player->m_bIsHeadCrabNow &&
        (player->pev->flags & FL_ONGROUND) == 0 &&
        target->pev->deadflag == DEAD_NO &&
        target->pev->health > 0.0f &&
        target->pev->takedamage != DAMAGE_NO &&
        target->Classify() != player->Classify() &&
        ZombieClassForHost(target) >= 0;
}

bool TryParasitizeHuman(CZombiePlayer *player, CBaseEntity *target)
{
    if (!IsValidParasiteTarget(player, target))
        return false;

    const int zombieClass = ZombieClassForHost(target);

    // HClawsTouch (original RVA 0x72DE0) stores the player's health,
    // briefly reduces health to one, and chooses the infected player class
    // from the host NPC's classname/body. Inventory removal happens once in
    // ApplyInfectedPlayerClass before the zombie claws are granted.
    player->m_iOldHealth = static_cast<int>(player->pev->health);
    player->pev->health = 1.0f;
    player->pev->velocity = g_vecZero;

    // The host is consumed by the successful parasitism. The original player
    // handler does not create a replacement NPC here; it changes the player's
    // zombie class and returns the player from headcrab form.
    target->pev->movetype = MOVETYPE_TOSS;
    target->pev->flags &= ~FL_ONGROUND;
    UTIL_Remove(target);

    ApplyInfectedPlayerClass(player, zombieClass);
    EMIT_SOUND_DYN(ENT(player->pev), CHAN_WEAPON,
                   RANDOM_SOUND_ARRAY(g_HeadCrabAttackSounds),
                   1.0f, ATTN_NORM, 0, PITCH_NORM);
    player->SetAnimation(PLAYER_ATTACK1);
    return true;
}

bool TryParasitizeFromAttack(CZombiePlayer *player, float range)
{
    if (!player || !player->m_bIsHeadCrabNow ||
        (player->pev->flags & FL_ONGROUND) != 0)
        return false;

    UTIL_MakeVectors(player->pev->v_angle);
    const Vector start = player->GetGunPosition();
    const Vector end = start + gpGlobals->v_forward * range;
    TraceResult trace;
    UTIL_TraceHull(start, end, dont_ignore_monsters, head_hull,
                   player->edict(), &trace);

    if (FNullEnt(trace.pHit))
        return false;

    CBaseEntity *target = CBaseEntity::Instance(trace.pHit);
    if (!IsValidParasiteTarget(player, target))
        return false;

    // Defer inventory replacement until the next PlayerThink. This attack
    // is currently executing inside CBasePlayerWeapon::ItemPostFrame.
    player->m_hPendingHost = target;
    player->m_bPendingParasitism = TRUE;
    return true;
}


float ZombieClassHealthCap(const CZombiePlayer *player)
{
    if (player->m_iZombieClass == 1)
        return player->m_bCrHealthUp ? 45.0f : 40.0f;
    if (player->m_iZombieClass == 2)
        return 25.0f;
    return 30.0f;
}

void UpdateZombieClassHealth(CZombiePlayer *player)
{
    const float healthCap = ZombieClassHealthCap(player);
    player->pev->max_health = healthCap;
    if (player->pev->health > healthCap)
        player->pev->health = healthCap;
}

void ApplyCrabSuit(CZombiePlayer *player)
{
    float health = 30.0f;
    float maxSpeed = 80.0f;
    float viewHeight = 28.0f;

    if (player->m_iZombieClass == 1)
    {
        health = 40.0f;
        maxSpeed = 100.0f;
    }
    else if (player->m_iZombieClass == 2)
    {
        health = 25.0f;
        maxSpeed = 60.0f;
        viewHeight = 14.0f;
    }

    // Original item_crabsuit writes pev->maxspeed at entvars +0x1BC.
    // It does not grant armor.
    player->pev->health = health;
    player->pev->max_health = health;
    player->pev->maxspeed = maxSpeed;
    player->pev->view_ofs.z = viewHeight;
    player->m_flHPRegenTime = gpGlobals->time + 10.0f;
    player->SetZombieBloodColor(BLOOD_COLOR_GREEN);
    player->pev->weapons |= WEAPON_ZOMBIE_CRAB_SUIT;
}
}

TYPEDESCRIPTION CZombiePlayer::m_SaveData[] =
{
    DEFINE_FIELD(CZombiePlayer, m_iDeadZombieBodyNum, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_bIsHeadCrabNow, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bHCCheatCheck, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flAPDecreaseTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_flAPFrDecreaseTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_flHPRegenTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_flZombify, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_bFrenzy, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bClaws, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bIsZombifying, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bFeromoneTimeNow, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flFeromoneTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_bSpawnedAsHeadcrab, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flBCRechargeTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_bCrabViewOn, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_iZombieClass, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_iExperience, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_bCrHealthUp, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCrArmorUp, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCrAcidThrow, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuLongJump, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuSilentWalk, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuIgnoreArmor, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrAmmoUp, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrBarnacle, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrZomFollow, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCrRegeneration, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCr30Percent, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCrRockets, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuFrenzy, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuStealth, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bRuCriticalStrike, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrBabyCrab, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrRessurect, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bBrDummy, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_iOldHealth, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_flThrowStrength, FIELD_FLOAT),
    DEFINE_FIELD(CZombiePlayer, m_flShieldTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_bShieldOn, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bCanGalluc, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bT2, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flT3, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_hPendingHost, FIELD_EHANDLE),
    DEFINE_FIELD(CZombiePlayer, m_bPendingParasitism, FIELD_BOOLEAN),
};
IMPLEMENT_SAVERESTORE(CZombiePlayer, CBasePlayer)

LINK_ENTITY_TO_CLASS(player, CZombiePlayer)

int ZombieEditionCanHavePlayerItem(CBasePlayer *player, CBasePlayerItem *item)
{
    if (!player || !item)
        return 0;

    // Zombie Edition has no stock Half-Life player arsenal. Until the
    // recovered baby-crab and barnacle weapons are ported, only the two
    // implemented claw weapons may enter a player's inventory.
    return IsHeadcrabWeapon(STRING(item->pev->classname)) ? 1 : 0;
}

int CZombiePlayer::Classify(void)
{
    // Infected players join the alien-monster faction, so stock zombies
    // and fast zombies recognize them as allies. While still in headcrab
    // form they use the stock headcrab prey class; NPC headcrabs separately
    // ignore all player entities in their leap-touch callback.
    if (m_bIsHeadCrabNow)
        return CLASS_ALIEN_PREY;

    if (m_iZombieClass >= 0 && m_iZombieClass <= 3)
        return CLASS_ALIEN_MONSTER;

    if ((pev->weapons & WEAPON_ZOMBIE_CRAB_SUIT) != 0)
        return CLASS_ALIEN_MONSTER;

    return CLASS_PLAYER;
}

void ZombieEditionPlayerSpawn(CBasePlayer *player)
{
    if (!player)
        return;

    CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);

    // Original CBasePlayer::Spawn resets the complete Zombie Edition player
    // state, including experience and purchased upgrades, on every life.
    zombiePlayer->m_iDeadZombieBodyNum = 0;
    zombiePlayer->m_bIsHeadCrabNow = FALSE;
    zombiePlayer->m_bHCCheatCheck = FALSE;
    zombiePlayer->m_flAPDecreaseTime = gpGlobals->time + 30.0f;
    zombiePlayer->m_flAPFrDecreaseTime = gpGlobals->time;
    zombiePlayer->m_flHPRegenTime = gpGlobals->time + 10.0f;
    zombiePlayer->m_flZombify = 0.0f;
    zombiePlayer->m_bFrenzy = FALSE;
    zombiePlayer->m_bClaws = FALSE;
    zombiePlayer->m_bIsZombifying = FALSE;
    zombiePlayer->m_bFeromoneTimeNow = FALSE;
    zombiePlayer->m_flFeromoneTime = gpGlobals->time;
    zombiePlayer->m_bSpawnedAsHeadcrab = FALSE;
    zombiePlayer->m_flBCRechargeTime = gpGlobals->time;
    zombiePlayer->m_bCrabViewOn = FALSE;
    zombiePlayer->m_iZombieClass = 4;
    zombiePlayer->m_iExperience = 0;

    zombiePlayer->m_bCrHealthUp = FALSE;
    zombiePlayer->m_bCrArmorUp = FALSE;
    zombiePlayer->m_bCrAcidThrow = FALSE;
    zombiePlayer->m_bRuLongJump = FALSE;
    zombiePlayer->m_bRuSilentWalk = FALSE;
    zombiePlayer->m_bRuIgnoreArmor = FALSE;
    zombiePlayer->m_bBrAmmoUp = FALSE;
    zombiePlayer->m_bBrBarnacle = FALSE;
    zombiePlayer->m_bBrZomFollow = FALSE;
    zombiePlayer->m_bCrRegeneration = FALSE;
    zombiePlayer->m_bCr30Percent = FALSE;
    zombiePlayer->m_bCrRockets = FALSE;
    zombiePlayer->m_bRuFrenzy = FALSE;
    zombiePlayer->m_bRuStealth = FALSE;
    zombiePlayer->m_bRuCriticalStrike = FALSE;
    zombiePlayer->m_bBrBabyCrab = FALSE;
    zombiePlayer->m_bBrRessurect = FALSE;
    zombiePlayer->m_bBrDummy = FALSE;

    zombiePlayer->m_iOldHealth = 0;
    zombiePlayer->m_hPendingHost = NULL;
    zombiePlayer->m_bPendingParasitism = FALSE;
    zombiePlayer->m_flThrowStrength = -2.0f;
    zombiePlayer->m_flShieldTime = gpGlobals->time + 2.0f;
    zombiePlayer->m_bShieldOn = FALSE;
    zombiePlayer->m_bCanGalluc = TRUE;
    zombiePlayer->m_bT2 = FALSE;
    zombiePlayer->m_flT3 = 0.0f;

    player->pev->weapons &= ~WEAPON_ZOMBIE_CRAB_SUIT;
    player->pev->weapons &= ~(1 << WEAPON_SUIT);
    player->pev->gravity = 1.0f;
}

void UpdatePlayerRegeneration(CZombiePlayer *player)
{
    if (player->m_bCrRegeneration &&
        gpGlobals->time >= player->m_flHPRegenTime &&
        player->pev->health < player->pev->max_health)
    {
        player->pev->health += 1.0f;
        if (player->pev->health > player->pev->max_health)
            player->pev->health = player->pev->max_health;
        player->m_flHPRegenTime = gpGlobals->time + 10.0f;
    }

    // Original PlayerThink applies AP decay to maxspeed, not armor:
    // one point every 0.3 seconds while the shield is off, plus one point
    // every 30 seconds unconditionally.
    if (player->pev->maxspeed > 0.0f &&
        !player->m_bShieldOn &&
        gpGlobals->time >= player->m_flAPFrDecreaseTime)
    {
        player->pev->maxspeed -= 1.0f;
        if (player->pev->maxspeed < 0.0f)
            player->pev->maxspeed = 0.0f;
        player->m_flAPFrDecreaseTime = gpGlobals->time + 0.3f;
    }

    if (player->pev->maxspeed > 0.0f &&
        gpGlobals->time >= player->m_flAPDecreaseTime)
    {
        player->pev->maxspeed -= 1.0f;
        if (player->pev->maxspeed < 0.0f)
            player->pev->maxspeed = 0.0f;
        player->m_flAPDecreaseTime = gpGlobals->time + 30.0f;
    }
}

void CZombiePlayer::HClawsTouch(CBaseEntity *other)
{
    if (!m_bIsHeadCrabNow || !other)
    {
        SetTouch(NULL);
        return;
    }

    if (!other->pev)
        return;

    // The original callback is installed by weapon_hclaws::Deploy; it does
    // not depend on m_pActiveItem remaining valid during the touch callback.

    // The original callback disables itself when the headcrab has landed.
    if ((pev->flags & FL_ONGROUND) != 0)
    {
        SetTouch(NULL);
        return;
    }

    // Physical collision is sufficient. The original routine's trace is
    // an attack trace, not a requirement that the trace hit pointer equal
    // the collision callback's other-entity pointer.
    (void)TryParasitizeHuman(this, other);
}


void ZombieEditionPlayerThink(CBasePlayer *player)
{
    if (!player || player->pev->deadflag != DEAD_NO)
        return;

    CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);

    // The stock HEV suit is never part of Zombie Edition, including when a
    // map or game-rules spawn path tries to grant it after player creation.
    player->pev->weapons &= ~(1 << WEAPON_SUIT);

    // The original map spawnflag 32 activates the headcrab start path.
    // Player-wide health, armor, and parasitism rules run in every game mode.
    const bool headcrabStart =
        (player->pev->spawnflags & ZOMBIE_SPAWN_HEADCRAB) != 0;

    // Original StartAsHeadcrab runs before the remaining PlayerThink state
    // updates, so the low headcrab camera height is applied in this same tick.
    if (headcrabStart && !zombiePlayer->m_bSpawnedAsHeadcrab)
    {
        player->pev->flags |= FL_DUCKING;
        player->pev->gravity = 1.0f;

        // GiveNamedItem dispatches item_crabsuit::MyTouch synchronously.
        // Set the headcrab state first so the pickup selects weapon_hclaws
        // (v_hclaws.mdl), rather than the zombie-arm weapon_claws.
        zombiePlayer->m_bIsHeadCrabNow = TRUE;
        zombiePlayer->m_bSpawnedAsHeadcrab = TRUE;
        player->GiveNamedItem("item_crabsuit");
        // StartAsHeadCrab in the original DLL writes maxspeed=0 after the
        // pickup, which permanently immobilizes the player in this port.
        // Keep the crab-suit class speed so the player can leap and parasitize.

    }

    // Original PlayerThink runs these player-wide systems regardless of
    // whether this map starts the player as a headcrab.
    UpdatePlayerRegeneration(zombiePlayer);
    UpdateZombieClassHealth(zombiePlayer);

    // Complete attack-triggered infection only after ItemPostFrame has
    // returned, so removing weapon_hclaws cannot invalidate its active call.
    if (zombiePlayer->m_bPendingParasitism)
    {
        CBaseEntity *host = CBaseEntity::Instance(
            zombiePlayer->m_hPendingHost.Get());
        zombiePlayer->m_hPendingHost = NULL;
        zombiePlayer->m_bPendingParasitism = FALSE;
        if (TryParasitizeHuman(zombiePlayer, host))
            return;
    }

    // Headcrab form uses a one-unit eye height and clears the transient
    // zombifying state, matching the original PlayerThink path.
    if (zombiePlayer->m_bIsHeadCrabNow)
    {
        player->pev->view_ofs.z = 1.0f;
        zombiePlayer->m_bIsZombifying = FALSE;

        if (player->pev->flags & FL_ONGROUND)
        {
            player->SetTouch(NULL);
        }
        else
        {
            // Keep the player collision callback armed even if the weapon
            // was already active when the crab suit was granted.
            zombiePlayer->SetTouch(&CZombiePlayer::HClawsTouch);

            // Some Xash movement paths dispatch touch only for the other
            // entity. Sphere overlap is a deterministic fallback for a
            // headcrab physically contacting a human host.
            CBaseEntity *candidate = NULL;
            const Vector playerMin = player->pev->origin + player->pev->mins;
            const Vector playerMax = player->pev->origin + player->pev->maxs;
            while ((candidate = UTIL_FindEntityInSphere(
                        candidate, player->pev->origin, 128.0f)) != NULL)
            {
                if (candidate == player || !candidate->pev)
                    continue;

                const Vector hostMin = candidate->pev->origin + candidate->pev->mins;
                const Vector hostMax = candidate->pev->origin + candidate->pev->maxs;
                const bool overlaps =
                    playerMin.x <= hostMax.x && playerMax.x >= hostMin.x &&
                    playerMin.y <= hostMax.y && playerMax.y >= hostMin.y &&
                    playerMin.z <= hostMax.z && playerMax.z >= hostMin.z;

                if (overlaps && TryParasitizeHuman(zombiePlayer, candidate))
                    return;
            }
        }
    }
}

class CItemCrabSuit : public CItem
{
public:
    void Spawn() override
    {
        Precache();
        SET_MODEL(ENT(pev), "models/headcrab.mdl");
        CItem::Spawn();
    }

    BOOL MyTouch(CBasePlayer *player) override
    {
        if (!player)
            return FALSE;

        CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);
        if (player->pev->weapons & WEAPON_ZOMBIE_CRAB_SUIT)
            return FALSE;

        // The original item removes the previous weapon set before giving
        // claws. Its choice is made from IsHeadCrabNow at pickup time; the
        // map-start path sets that flag before granting this item.
        player->RemoveAllItems(TRUE);
        player->GiveNamedItem(
            zombiePlayer->m_bIsHeadCrabNow ? "weapon_hclaws" : "weapon_claws");

        ApplyCrabSuit(zombiePlayer);
        return TRUE;
    }

private:
    void Precache() override
    {
        PRECACHE_MODEL("models/headcrab.mdl");
    }
};

LINK_ENTITY_TO_CLASS(item_crabsuit, CItemCrabSuit)

class CWeaponCrabClaws : public CBasePlayerWeapon
{
public:
    void Spawn() override
    {
        Precache();
        m_iId = m_iWeaponId;
        m_iClip = -1;
        m_iDefaultAmmo = 0;
        SET_MODEL(ENT(pev), "models/w_crowbar.mdl");
        FallInit();
    }

    int GetItemInfo(ItemInfo *info) override
    {
        if (!info)
            return 0;

        info->iSlot = 0;
        info->iPosition = m_iWeaponPosition;
        info->pszAmmo1 = NULL;
        info->iMaxAmmo1 = -1;
        info->pszAmmo2 = NULL;
        info->iMaxAmmo2 = -1;
        info->pszName = m_pszClassname;
        info->iMaxClip = -1;
        info->iId = m_iWeaponId;
        info->iFlags = 0;
        info->iWeight = 0;
        return 1;
    }

    BOOL Deploy() override
    {
        const BOOL deployed = DefaultDeploy(m_pszViewModel,
                                            "models/p_crowbar.mdl",
                                            1, "claws");
        if (deployed && m_pPlayer)
            static_cast<CZombiePlayer *>(m_pPlayer)->m_bClaws = TRUE;
        return deployed;
    }

    void Holster(int skiplocal = 0) override
    {
        if (m_pPlayer)
            static_cast<CZombiePlayer *>(m_pPlayer)->m_bClaws = FALSE;
        CBasePlayerWeapon::Holster(skiplocal);
    }

    void PrimaryAttack() override
    {
        if (m_pPlayer &&
            TryParasitizeFromAttack(static_cast<CZombiePlayer *>(m_pPlayer), 64.0f))
            return;

        CrabClawAttack(gSkillData.zombieDmgOneSlash, 64.0f, 1.0f);
    }

    void SecondaryAttack() override
    {
        if (m_pPlayer &&
            TryParasitizeFromAttack(static_cast<CZombiePlayer *>(m_pPlayer), 64.0f))
            return;

        CrabClawAttack(gSkillData.zombieDmgBothSlash, 64.0f, 1.0f);
    }

    void WeaponIdle() override
    {
        if (m_flTimeWeaponIdle > gpGlobals->time)
            return;

        SendWeaponAnim(0);
        m_flTimeWeaponIdle = gpGlobals->time + 2.0f;
    }

protected:
    void Precache() override
    {
        PRECACHE_MODEL(m_pszViewModel);
        PRECACHE_MODEL("models/p_crowbar.mdl");
        PRECACHE_MODEL("models/w_crowbar.mdl");
        PRECACHE_MODEL("sprites/flare3.spr");
        PRECACHE_MODEL("sprites/bigspit.spr");
        PRECACHE_MODEL("sprites/tinyspit.spr");
        PRECACHE_SOUND("bullchicken/bc_acid1.wav");
        PRECACHE_SOUND("bullchicken/bc_spithit1.wav");
        PRECACHE_SOUND("bullchicken/bc_spithit2.wav");
        PRECACHE_SOUND("zombie/zo_attack1.wav");
        PRECACHE_SOUND("zombie/zo_attack2.wav");
        PRECACHE_SOUND("zombie/claw_miss1.wav");
        PRECACHE_SOUND("zombie/claw_strike1.wav");
        PRECACHE_SOUND("zombie/claw_strike2.wav");
        PRECACHE_SOUND("zombie/claw_strike3.wav");
        PRECACHE_EVENT(1, "events/crowbar.sc");
    }

    virtual const char *HitSound()
    {
        return RANDOM_SOUND_ARRAY(g_CrabClawHitSounds);
    }

    virtual const char *MissSound()
    {
        return RANDOM_SOUND_ARRAY(g_CrabClawMissSounds);
    }

    void CrabClawAttack(float damage, float range, float delay)
    {
        if (!m_pPlayer || m_flNextPrimaryAttack > gpGlobals->time)
            return;

        UTIL_MakeVectors(m_pPlayer->pev->v_angle);
        const Vector source = m_pPlayer->GetGunPosition();
        const Vector end = source + gpGlobals->v_forward * range;

        TraceResult trace;
        UTIL_TraceHull(source, end, dont_ignore_monsters, head_hull,
                       m_pPlayer->edict(), &trace);

        CBaseEntity *hit = (trace.flFraction < 1.0f && trace.pHit)
            ? CBaseEntity::Instance(trace.pHit) : NULL;

        if (hit && hit->pev->takedamage != DAMAGE_NO)
        {
            hit->TakeDamage(m_pPlayer->pev, m_pPlayer->pev,
                            damage, DMG_SLASH);
            EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON,
                           HitSound(), 0.9f, ATTN_NORM, 0,
                           RANDOM_LONG(95, 105));
        }
        else
        {
            EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON,
                           MissSound(), 0.8f, ATTN_NORM, 0,
                           RANDOM_LONG(95, 105));
        }

        m_pPlayer->SetAnimation(PLAYER_ATTACK1);
        SendWeaponAnim(RANDOM_LONG(1, 2));
        m_flNextPrimaryAttack = gpGlobals->time + delay;
        m_flNextSecondaryAttack = gpGlobals->time + delay;
        m_flTimeWeaponIdle = gpGlobals->time + 1.0f;
    }

    int m_iWeaponId = 16; // Custom ID; stock ID 5 belongs to the chaingun.
    int m_iWeaponPosition = 1;
    const char *m_pszClassname = "weapon_claws";
    const char *m_pszViewModel = "models/v_zclaws.mdl";
    float m_flDamage = 15.0f;
    float m_flHeavyDamage = 22.0f;
    float m_flAttackDelay = 0.65f;
    float m_flHeavyAttackDelay = 0.9f;
};

class CWeaponHCrabClaws : public CWeaponCrabClaws
{
public:
    BOOL Deploy() override
    {
        const BOOL deployed = DefaultDeploy(m_pszViewModel,
                                            "models/p_crowbar.mdl",
                                            1, "hclaws");
        if (deployed && m_pPlayer)
        {
            CZombiePlayer *player = static_cast<CZombiePlayer *>(m_pPlayer);
            player->m_bClaws = TRUE;
            player->SetTouch(&CZombiePlayer::HClawsTouch);
        }
        return deployed;
    }

    void Holster(int skiplocal = 0) override
    {
        if (m_pPlayer)
        {
            CZombiePlayer *player = static_cast<CZombiePlayer *>(m_pPlayer);
            player->m_bClaws = FALSE;
        }
        CBasePlayerWeapon::Holster(skiplocal);
    }

protected:
    void Precache() override
    {
        PRECACHE_MODEL(m_pszViewModel);
        PRECACHE_MODEL("models/p_crowbar.mdl");
        PRECACHE_MODEL("models/w_crowbar.mdl");
        PRECACHE_SOUND("headcrab/hc_attack1.wav");
        PRECACHE_SOUND("headcrab/hc_attack2.wav");
        PRECACHE_SOUND("headcrab/hc_attack3.wav");
        PRECACHE_SOUND("headcrab/hc_headbite.wav");
        PRECACHE_EVENT(1, "events/crowbar.sc");
    }

    const char *HitSound() override
    {
        return RANDOM_SOUND_ARRAY(g_HeadCrabAttackSounds);
    }

    const char *MissSound() override
    {
        return "headcrab/hc_headbite.wav";
    }

public:
    CWeaponHCrabClaws()
    {
        m_iWeaponId = 17; // Custom ID; stock ID 13 belongs to the tripmine.
        m_iWeaponPosition = 2;
        m_pszClassname = "weapon_hclaws";
        m_pszViewModel = "models/v_hclaws.mdl";
        m_flDamage = 0.0f;
        m_flHeavyDamage = 0.0f;
        m_flAttackDelay = 1.0f;
        m_flHeavyAttackDelay = 1.0f;
    }
};

LINK_ENTITY_TO_CLASS(weapon_claws, CWeaponCrabClaws)
LINK_ENTITY_TO_CLASS(weapon_hclaws, CWeaponHCrabClaws)
