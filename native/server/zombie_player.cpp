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
constexpr int FL_ZOMBIE_CRAB_SUIT = 0x40000000;

bool IsHeadcrabWeapon(const char *classname)
{
    return classname &&
        (!strcmp(classname, "weapon_claws") ||
         !strcmp(classname, "weapon_hclaws"));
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
    float armor = 80.0f;
    float viewHeight = 28.0f;

    if (player->m_iZombieClass == 1)
    {
        health = 40.0f;
        armor = 100.0f;
    }
    else if (player->m_iZombieClass == 2)
    {
        health = 25.0f;
        armor = 60.0f;
        viewHeight = 14.0f;
    }

    // The original item_crabsuit writes pev->armorvalue here, not maxspeed.
    player->pev->health = health;
    player->pev->max_health = health;
    player->pev->armorvalue = armor;
    player->pev->view_ofs.z = viewHeight;
    player->m_flAPDecreaseTime = 0.0f;
    player->m_flAPFrDecreaseTime = gpGlobals->time + 30.0f;
    player->m_flHPRegenTime = gpGlobals->time + 10.0f;
    player->SetZombieBloodColor(BLOOD_COLOR_GREEN);
    player->pev->flags |= FL_ZOMBIE_CRAB_SUIT;
}
}

TYPEDESCRIPTION CZombiePlayer::m_SaveData[] =
{
    DEFINE_FIELD(CZombiePlayer, m_iDeadZombieBodyNum, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_bZombiePlayerInitialized, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flNextHeadcrabTouch, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_bIsHeadCrabNow, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_bHCCheatCheck, FIELD_BOOLEAN),
    DEFINE_FIELD(CZombiePlayer, m_flAPDecreaseTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_flAPFrDecreaseTime, FIELD_TIME),
    DEFINE_FIELD(CZombiePlayer, m_flHPRegenTime, FIELD_TIME),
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
    DEFINE_FIELD(CZombiePlayer, m_iCanGalluc, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_iT2, FIELD_INTEGER),
    DEFINE_FIELD(CZombiePlayer, m_iT3, FIELD_INTEGER),
};
IMPLEMENT_SAVERESTORE(CZombiePlayer, CBasePlayer)

LINK_ENTITY_TO_CLASS(player, CZombiePlayer)

int gmsgZombieExp = 0;

void CZombiePlayer::AddExperience(int amount)
{
    if (amount <= 0)
        return;

    m_iExperience += amount;

    if (gmsgZombieExp)
    {
        MESSAGE_BEGIN(MSG_ONE, gmsgZombieExp, NULL, pev);
        WRITE_BYTE(amount > 255 ? 255 : amount);
        MESSAGE_END();
    }
}

int ZombieEditionCanHavePlayerItem(CBasePlayer *player, CBasePlayerItem *item)
{
    if (!player || !item)
        return 1;

    CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);
    const bool isCrabPlayer =
        zombiePlayer->m_bIsHeadCrabNow ||
        (player->pev->flags & FL_ZOMBIE_CRAB_SUIT) != 0;

    if (!isCrabPlayer)
        return 1;

    return IsHeadcrabWeapon(STRING(item->pev->classname)) ? 1 : 0;
}

void ZombieEditionPlayerSpawn(CBasePlayer *player)
{
    if (!player)
        return;

    CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);
    if (zombiePlayer->m_bZombiePlayerInitialized)
        return;

    zombiePlayer->m_bZombiePlayerInitialized = TRUE;
    zombiePlayer->m_flNextHeadcrabTouch = 0.0f;
    zombiePlayer->m_iDeadZombieBodyNum = 0;
    zombiePlayer->m_bIsHeadCrabNow = FALSE;
    zombiePlayer->m_bHCCheatCheck = FALSE;
    zombiePlayer->m_flAPDecreaseTime = 0.0f;
    zombiePlayer->m_flAPFrDecreaseTime = gpGlobals->time + 30.0f;
    zombiePlayer->m_flHPRegenTime = gpGlobals->time + 10.0f;
    zombiePlayer->m_bFrenzy = FALSE;
    zombiePlayer->m_bClaws = FALSE;
    zombiePlayer->m_bIsZombifying = FALSE;
    zombiePlayer->m_bFeromoneTimeNow = FALSE;
    zombiePlayer->m_flFeromoneTime = 0.0f;
    zombiePlayer->m_bSpawnedAsHeadcrab = FALSE;
    zombiePlayer->m_flBCRechargeTime = 0.0f;
    zombiePlayer->m_bCrabViewOn = FALSE;
    zombiePlayer->m_iZombieClass = 0;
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
    zombiePlayer->m_flThrowStrength = 0.0f;
    zombiePlayer->m_flShieldTime = 0.0f;
    zombiePlayer->m_bShieldOn = FALSE;
    zombiePlayer->m_iCanGalluc = 0;
    zombiePlayer->m_iT2 = 0;
    zombiePlayer->m_iT3 = 0;

    zombiePlayer->pev->flags &= ~FL_ZOMBIE_CRAB_SUIT;
    zombiePlayer->pev->health = 30.0f;
    zombiePlayer->pev->max_health = 30.0f;
    zombiePlayer->pev->view_ofs = Vector(0, 0, 28);
    zombiePlayer->SetZombieBloodColor(BLOOD_COLOR_RED);
}

void CZombiePlayer::HClawsTouch(CBaseEntity *other)
{
    if (!m_bIsHeadCrabNow)
    {
        m_bClaws = FALSE;
        SetTouch(NULL);
        return;
    }

    if (!other || other == this || !other->pev ||
        other->pev->takedamage == DAMAGE_NO ||
        other->pev->deadflag != DEAD_NO ||
        gpGlobals->time < m_flNextHeadcrabTouch)
        return;

    // The original callback rejects entities with the same classification.
    if (other->Classify() == Classify())
        return;

    other->TakeDamage(pev, pev, gSkillData.headcrabDmgBite, DMG_SLASH);

    UTIL_MakeVectors(pev->angles);
    other->pev->velocity = other->pev->velocity + gpGlobals->v_forward * 100.0f;
    EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON,
                   "headcrab/hc_headbite.wav", 0.9f, ATTN_NORM,
                   0, RANDOM_LONG(95, 105));

    m_flNextHeadcrabTouch = gpGlobals->time + 0.5f;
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

    // The original PlayerThink drains one armor point every 30 seconds.
    if (player->pev->armorvalue > 0.0f &&
        gpGlobals->time >= player->m_flAPFrDecreaseTime)
    {
        player->pev->armorvalue -= 1.0f;
        if (player->pev->armorvalue < 0.0f)
            player->pev->armorvalue = 0.0f;
        player->m_flAPFrDecreaseTime = gpGlobals->time + 30.0f;
    }
}

void ZombieEditionPlayerThink(CBasePlayer *player)
{
    if (!player || player->pev->deadflag != DEAD_NO)
        return;

    CZombiePlayer *zombiePlayer = static_cast<CZombiePlayer *>(player);

    // Keep this player-specific behavior out of Deathmatch/Co-op/CTF unless
    // the map explicitly spawns this player as a headcrab or grants the suit.
    const bool headcrabStart =
        (player->pev->spawnflags & ZOMBIE_SPAWN_HEADCRAB) != 0;
    const bool crabPlayer = zombiePlayer->m_bIsHeadCrabNow ||
        (player->pev->flags & FL_ZOMBIE_CRAB_SUIT) != 0;
    if (!headcrabStart && !crabPlayer)
        return;

    // Original CBasePlayer::PlayerThink (RVA 0x74510) enforces class health
    // caps continuously, including the +5 health upgrade for class 1.
    UpdateZombieClassHealth(zombiePlayer);
    UpdatePlayerRegeneration(zombiePlayer);

    // info_player_start spawnflag 32 is "Headcrab from start" in the
    // original FGD. The original gives the crab suit before setting
    // IsHeadCrabNow and SpawnedAsHeadcrab.
    if ((player->pev->spawnflags & ZOMBIE_SPAWN_HEADCRAB) != 0 &&
        !zombiePlayer->m_bSpawnedAsHeadcrab)
    {
        player->pev->flags |= FL_DUCKING;
        player->pev->view_ofs = Vector(0, 0, 1);

        player->GiveNamedItem("item_crabsuit");

        // Original StartAsHeadcrab sets pev->gravity to zero during the
        // initial conversion; it does not freeze maxspeed.
        player->pev->gravity = 0.0f;
        zombiePlayer->m_bIsHeadCrabNow = TRUE;
        zombiePlayer->m_bSpawnedAsHeadcrab = TRUE;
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
        if (player->pev->flags & FL_ZOMBIE_CRAB_SUIT)
            return FALSE;

        // The original item removes the previous weapon set before giving
        // claws. It selects hclaws only when IsHeadCrabNow was already set;
        // the map's headcrab-start path marks that state after this pickup.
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
                                            1, "crowbar");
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
        CrabClawAttack(m_flDamage, m_flAttackDelay);
    }

    void SecondaryAttack() override
    {
        CrabClawAttack(m_flHeavyDamage, m_flHeavyAttackDelay);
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

    void CrabClawAttack(float damage, float delay)
    {
        if (!m_pPlayer)
            return;

        UTIL_MakeVectors(m_pPlayer->pev->v_angle);
        const Vector source = m_pPlayer->GetGunPosition();
        const Vector end = source + gpGlobals->v_forward * 64.0f;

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

    int m_iWeaponId = 5;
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
                                            1, "crowbar");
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
            player->SetTouch(NULL);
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
        m_iWeaponId = 13;
        m_iWeaponPosition = 2;
        m_pszClassname = "weapon_hclaws";
        m_pszViewModel = "models/v_hclaws.mdl";
        m_flDamage = 25.0f;
        m_flHeavyDamage = 35.0f;
        m_flAttackDelay = 0.55f;
        m_flHeavyAttackDelay = 0.8f;
    }
};

LINK_ENTITY_TO_CLASS(weapon_claws, CWeaponCrabClaws)
LINK_ENTITY_TO_CLASS(weapon_hclaws, CWeaponHCrabClaws)
