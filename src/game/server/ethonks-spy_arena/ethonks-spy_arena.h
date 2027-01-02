#ifndef SPY_ARENA_H
#define SPY_ARENA_H
#pragma once
 
class CTakeDamageInfo;
extern ConVar spy_arena;
 
bool SpyArena_BlocksDamage( const CTakeDamageInfo &info );
 
#endif