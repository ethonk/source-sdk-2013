#include "cbase.h"
#include "tf_player.h"
#include "ethonks-spy_arena.h"
#include "tier0/memdbgon.h"   // always last

ConVar ethonks_spy_arena( "spy_arena", "1", FCVAR_NOTIFY, "Turns the Spy Arena rules on" );

// CONFIG: the only weapons a Spy gets to keep.
static const int ALLOWED_WEAPONS[] =
{
    TF_WEAPON_KNIFE,
    TF_WEAPON_INVIS,   // the invisibility watch
};

static bool IsAllowed( int iWeaponID )
{
    for ( int i = 0; i < ARRAYSIZE( ALLOWED_WEAPONS ); i++ )
    {
        if ( ALLOWED_WEAPONS[i] == iWeaponID ) return true;
    }
    
    return false;
}

// Removes every weapon that isn't in ALLOWED_WEAPONS.
void SpyArena_SetupSpy( CTFPlayer *pPlayer )
{
    if ( !ethonks_spy_arena.GetBool() )
        return;

    // Hold the knife first, so we never delete the weapon in hand.
    pPlayer->Weapon_Switch( pPlayer->Weapon_OwnsThisID( TF_WEAPON_KNIFE ) );

    for ( int i = 0; i < pPlayer->WeaponCount(); i++ )
    {
        CTFWeaponBase *pWeapon = dynamic_cast< CTFWeaponBase * >( pPlayer->GetWeapon( i ) );
        if ( pWeapon && !IsAllowed( pWeapon->GetWeaponID() ) )
            pPlayer->TFWeaponRemove( pWeapon->GetWeaponID() );
    }
}