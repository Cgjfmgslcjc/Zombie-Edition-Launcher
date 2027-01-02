#pragma once

class CBasePlayer;
class CBasePlayerItem;

int ZombieEditionCanHavePlayerItem(CBasePlayer *player, CBasePlayerItem *item);
void ZombieEditionPlayerSpawn(CBasePlayer *player);
void ZombieEditionPlayerThink(CBasePlayer *player);
