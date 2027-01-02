#ifndef SPY_ARENA_H
#define SPY_ARENA_H

#pragma once
 
class CTFPlayer;
class CTakeDamageInfo;

extern ConVar ethonks_spy_arena;
 
bool SpyArena_BlocksDamage( const CTakeDamageInfo &info );

void SpyArena_SetupSpy(CTFPlayer *pPlayer);
 
#endif