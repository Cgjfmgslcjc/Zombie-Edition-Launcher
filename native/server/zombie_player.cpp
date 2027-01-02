#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "items.h"
#include "skill.h"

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

// The portable CBasePlayer has no fields for these original Zombie Edition
// states. Keep them in unused entvars user fields so they survive save/restore.
bool IsHeadcrabWeapon(const char *classname)
{
    return classname &&
        (!strcmp(classname, "weapon_claws") ||
         !strcmp(classname, "weapon_hclaws"));
}

void ApplyCrabSuit(CBasePlayer *player)
{
    const int zombieClass = player->pev->iuser1;
    float health = 30.0f;
    float maxSpeed = 80.0f;
    float viewHeight = 28.0f;

    if (zombieClass == 1)
    {
        health = 40.0f;
        maxSpeed = 100.0f;
    }
    else if (zombieClass == 2)
    {
        health = 25.0f;
        maxSpeed = 60.0f;
        viewHeight = 14.0f;
    }

    player->pev->health = health;
    player->pev->max_health = health;
    player->pev->maxspeed = maxSpeed;
    player->pev->view_ofs.z = viewHeight;
    player->pev->flags |= FL_ZOMBIE_CRAB_SUIT;
}
}

int ZombieEditionCanHavePlayerItem(CBasePlayer *player, CBasePlayerItem *item)
{
    if (!player || !item)
        return 1;

    const bool isCrabPlayer =
        player->pev->iuser3 != 0 ||
        (player->pev->flags & FL_ZOMBIE_CRAB_SUIT) != 0;

    if (!isCrabPlayer)
        return 1;

    return IsHeadcrabWeapon(STRING(item->pev->classname)) ? 1 : 0;
}

void ZombieEditionPlayerSpawn(CBasePlayer *player)
{
    if (!player)
        return;

    player->pev->iuser1 = 0;
    player->pev->iuser2 = 0;
    player->pev->iuser3 = 0;
    player->pev->iuser4 = 0;
    player->pev->flags &= ~FL_ZOMBIE_CRAB_SUIT;

    // Recovered from the original CBasePlayer::Spawn routine.
    player->pev->health = 30.0f;
    player->pev->max_health = 30.0f;
    player->pev->maxspeed = 80.0f;
    player->pev->view_ofs = Vector(0, 0, 28);
}

void ZombieEditionPlayerThink(CBasePlayer *player)
{
    if (!player || player->pev->deadflag != DEAD_NO)
        return;

    // info_player_start spawnflag 32 is explicitly named
    // "Headcrab from start" in the original Zombie Edition FGD.
    if ((player->pev->spawnflags & ZOMBIE_SPAWN_HEADCRAB) != 0 &&
        player->pev->iuser4 == 0)
    {
        player->pev->flags |= FL_DUCKING;
        player->pev->view_ofs = Vector(0, 0, 1);

        // The original order is significant: item_crabsuit chooses the
        // ordinary claws before the spawn routine marks IsHeadCrabNow.
        player->GiveNamedItem("item_crabsuit");

        player->pev->maxspeed = 0.0f;
        player->pev->iuser3 = 1;
        player->pev->iuser4 = 1;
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
        if (!player || (player->pev->flags & FL_ZOMBIE_CRAB_SUIT))
            return FALSE;

        // The original item removes the previous weapon set before giving
        // claws. It selects hclaws only when IsHeadCrabNow was already set;
        // the map's headcrab-start path marks that state after this pickup.
        player->RemoveAllItems(TRUE);
        player->GiveNamedItem(
            player->pev->iuser3 ? "weapon_hclaws" : "weapon_claws");

        ApplyCrabSuit(player);
        return TRUE;
    }

private:
    void Precache() override
    {
        PRECACHE_MODEL("models/headcrab.mdl");
        // Weapon models and sounds are precached by their own entities.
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
        if (m_pPlayer)
            m_pPlayer->pev->iuser2 = 1;
        return DefaultDeploy(m_pszViewModel, "models/p_crowbar.mdl",
                             1, "claws");
    }

    void Holster(int skiplocal = 0) override
    {
        if (m_pPlayer)
            m_pPlayer->pev->iuser2 = 0;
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
        UTIL_TraceHull(source, end, dont_ignore_monsters, human_hull,
                       m_pPlayer->edict(), &trace);

        CBaseEntity *hit = (trace.flFraction < 1.0f && trace.pHit)
            ? CBaseEntity::Instance(trace.pHit) : NULL;

        if (hit && hit->pev->takedamage != DAMAGE_NO)
        {
            hit->TakeDamage(m_pPlayer->pev, m_pPlayer->pev,
                            damage, DMG_SLASH);
            EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON,
                           HitSound(),
                           0.9f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
        }
        else
        {
            EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_WEAPON,
                           MissSound(),
                           0.8f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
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
        if (m_pPlayer)
            m_pPlayer->pev->iuser2 = 1;
        return DefaultDeploy(m_pszViewModel, "models/p_crowbar.mdl",
                             1, "hclaws");
    }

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

protected:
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
