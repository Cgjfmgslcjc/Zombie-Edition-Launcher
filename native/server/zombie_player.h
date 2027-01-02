#pragma once

#include "player.h"

class CBasePlayerItem;

// Extended player state recovered from Zombie Edition's CBasePlayer save table.
// The fields are named here instead of relying on the original 32-bit offsets.
class CZombiePlayer : public CBasePlayer
{
public:
    static TYPEDESCRIPTION m_SaveData[];
    int Save(CSave &save) override;
    int Restore(CRestore &restore) override;

    void SetZombieBloodColor(int color) { m_bloodColor = color; }
    void EXPORT HClawsTouch(CBaseEntity *other);
    int Classify(void) override;

    int m_iDeadZombieBodyNum;
    BOOL m_bIsHeadCrabNow;
    BOOL m_bHCCheatCheck;
    float m_flAPDecreaseTime;
    float m_flAPFrDecreaseTime;
    float m_flHPRegenTime;
    float m_flZombify;
    BOOL m_bFrenzy;
    BOOL m_bClaws;
    BOOL m_bIsZombifying;
    BOOL m_bFeromoneTimeNow;
    float m_flFeromoneTime;
    BOOL m_bSpawnedAsHeadcrab;
    float m_flBCRechargeTime;
    BOOL m_bCrabViewOn;
    int m_iZombieClass;
    int m_iExperience;

    BOOL m_bCrHealthUp;
    BOOL m_bCrArmorUp;
    BOOL m_bCrAcidThrow;
    BOOL m_bRuLongJump;
    BOOL m_bRuSilentWalk;
    BOOL m_bRuIgnoreArmor;
    BOOL m_bBrAmmoUp;
    BOOL m_bBrBarnacle;
    BOOL m_bBrZomFollow;
    BOOL m_bCrRegeneration;
    BOOL m_bCr30Percent;
    BOOL m_bCrRockets;
    BOOL m_bRuFrenzy;
    BOOL m_bRuStealth;
    BOOL m_bRuCriticalStrike;
    BOOL m_bBrBabyCrab;
    BOOL m_bBrRessurect;
    BOOL m_bBrDummy;

    int m_iOldHealth;
    float m_flThrowStrength;
    float m_flShieldTime;
    BOOL m_bShieldOn;
    BOOL m_bCanGalluc;
    BOOL m_bT2;
    float m_flT3;

    // One-frame deferred host conversion: attack callbacks must not remove
    // their own active weapon while ItemPostFrame is still on the stack.
    EHANDLE m_hPendingHost;
    BOOL m_bPendingParasitism;
};

int ZombieEditionCanHavePlayerItem(CBasePlayer *player, CBasePlayerItem *item);
void ZombieEditionPlayerSpawn(CBasePlayer *player);
void ZombieEditionPlayerThink(CBasePlayer *player);
