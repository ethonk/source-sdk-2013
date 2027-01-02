#include "cbase.h"
#include "tf_shareddefs.h"
#include "ethonks-spy_arena.h"
#include "tier0/memdbgon.h"   // always last

bool SpyArena_BlocksDamage( const CTakeDamageInfo &info )
{
    // Validate mode
    if ( !ethonks_spy_arena.GetBool() )
    {
        return false;
    }
    
    // Validate player attacker
    CBaseEntity *pAttacker = info.GetAttacker();
    if (!pAttacker || !pAttacker->IsPlayer())
    {
        return false;
    }
    
    // Validate damage type
    return info.GetDamageCustom() != TF_DMG_CUSTOM_BACKSTAB;
}