#include "cbase.h"
#include "tf_player.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "ethonks-spy_arena.h"
#include "tier0/memdbgon.h"   // always last
 
ConVar spy_arena( "spy_arena", "1", FCVAR_NOTIFY, "Turns the Spy Arena rules on" );

// CONFIG: the only weapons a Spy gets to keep.
static const int ALLOWED_WEAPONS[] =
{
    TF_WEAPON_KNIFE,    // the base knife
    TF_WEAPON_INVIS,    // the invisibility watch
};

static bool IsAllowed( int iWeaponID )
{
    for ( int i = 0; i < ARRAYSIZE( ALLOWED_WEAPONS ); i++ )
    {
        if ( ALLOWED_WEAPONS[i] == iWeaponID )
            return true;
    }
    return false;
}

class CSpyArena : public CAutoGameSystem, public CGameEventListener
{
public:
    
    CSpyArena() : CAutoGameSystem( "SpyArena" ) {}
 
    virtual bool Init()
    {
        ListenForGameEvent( "post_inventory_application" );
        return true;
    }
 
    virtual void FireGameEvent( IGameEvent *pEvent )
    {
        if ( !spy_arena.GetBool() )
        {
            return;
        }
 
        CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByUserId( pEvent->GetInt( "userid" ) ) );
        if (pPlayer)
        {
            SetupSpy( pPlayer );
        }
    }
 
    // Setup involves removing weapons that are not the knife.
    void SetupSpy(CTFPlayer *pPlayer)
    {
        // Hold the knife first, so we never delete the weapon in hand.
        pPlayer->Weapon_Switch( pPlayer->Weapon_OwnsThisID( TF_WEAPON_KNIFE ) );

        // Iterate all weapons, remove whatever's banned.
        for ( int i = 0; i < pPlayer->WeaponCount(); i++ )
        {
            CTFWeaponBase *pWeapon = dynamic_cast< CTFWeaponBase * >( pPlayer->GetWeapon( i ) );
            if ( pWeapon && !IsAllowed( pWeapon->GetWeaponID() ) )
                pPlayer->TFWeaponRemove( pWeapon->GetWeaponID() );
        }
    }
};
 
static CSpyArena g_SpyArena;