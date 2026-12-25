#pragma once
#include "extdll.h"
bool ZombiePort_BeginConversion(edict_t *source, float firstStageDelay,
                                int sourceSkinMarker, int zombieBody);
void ZombiePort_ConvertBarney(edict_t *source);
void ZombiePort_ConvertGrunt1(edict_t *source);
void ZombiePort_ConvertGrunt2(edict_t *source);
void ZombiePort_ConvertScientist(edict_t *source);
