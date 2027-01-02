#ifndef SPY_ARENA_H
#define SPY_ARENA_H

#pragma once
 
class CTFPlayer;
class CTakeDamageInfo;

extern ConVar ethonks_spy_arena;
 
bool SpyArena_BlocksDamage( const CTakeDamageInfo &info );

void SpyArena_SetupSpy(CTFPlayer *pPlayer);
 
bool SpyArena_HasModifier( CTFPlayer *pPlayer, const char *pszTag );

void SpyArena_GiveRandom( CTFPlayer *pPlayer, const char *pszRarity );

void SpyArena_ClearModifiers( CTFPlayer *pPlayer );

bool SpyArena_HasGear( CTFPlayer *pPlayer, const char *pszGear );

#endif