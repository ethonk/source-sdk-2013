#include "cbase.h"
#include "tf_player.h"
#include "tf_gamerules.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "filesystem.h"
#include "ethonks-spy_arena.h"
#include "tf_weapon_invis.h"
#include "tier0/memdbgon.h"   // always last

static const char *MODIFIER_FILE = "scripts/ethonks-spy_arena/modifiers.txt";

class CSpyModifiers : public CAutoGameSystem, public CGameEventListener
{
public:
    
    CSpyModifiers() : CAutoGameSystem( "SpyModifiers" ) {}
    
    //
    
    virtual bool Init()
    {
        ListenForGameEvent("arena_round_start");
        return true;
    }
    
    virtual void FireGameEvent( IGameEvent *pEvent )
    {
        for (int i = 1; i <= gpGlobals->maxClients; i++)
        {
            CTFPlayer *pPlayer = ToTFPlayer(UTIL_PlayerByIndex(i));
            if (pPlayer)
            {
                ApplyModifiers(pPlayer);
            }
        }
    }
    
    virtual void LevelInitPreEntity()
    {
        for (int i = 0; i <= MAX_PLAYERS; i++)
        {
            m_Tags[i].RemoveAll();
        }
    }
    
    //
    
    void ApplyModifiers(CTFPlayer *pPlayer)
    {
        // 0. Load Modifiers
        KeyValuesAD kv("SpyModifiers");
        if (!kv->LoadFromFile(filesystem, MODIFIER_FILE, "GAME"))
        {
            return;
        }
        
        // 1. Remove all existing modifiers
        FOR_EACH_TRUE_SUBKEY( kv, pAny )
        {
            KeyValues *pOld = pAny->FindKey( "attributes" );
            if (!pOld) continue;
            
            FOR_EACH_VALUE( pOld, pAttribute )
            {
                pPlayer->RemoveCustomAttribute ( pAttribute->GetName() );
            }
        }
        
        // 2. Multiply together total modifications
        KeyValuesAD totals ( "totals" );
        CUtlVector < CUtlString > &tags = m_Tags[ pPlayer->entindex() ];
        for (int i = 0; i < tags.Count(); i++)
        {
            KeyValues *pModifier = kv->FindKey( tags[i].Get() );
            KeyValues *pAttributes = pModifier ? pModifier->FindKey( "attributes" ) : nullptr;
            if (!pAttributes) continue;
            
            FOR_EACH_VALUE( pAttributes, pAttribute )
            {
                const char *pszName = pAttribute->GetName();
                float flSoFar = totals->GetFloat( pszName, 1.0f ); // base value
                totals->SetFloat( pszName, flSoFar + ( pAttribute->GetFloat() - 1.0f ) );
            }
        }
        
        // 3. Grant Totals
        FOR_EACH_VALUE( totals, pTotal )
        {
            pPlayer->AddCustomAttribute( pTotal->GetName(), pTotal->GetFloat() );
        }
        
        // 4. Weapons remember old attribute values. Make them look again.
        TFGameRules()->FlushAllAttributeCaches();
        
        // 5. The watch only reads its rates when told to.
        CTFWeaponInvis *pWatch = dynamic_cast< CTFWeaponInvis * >( pPlayer->Weapon_OwnsThisID( TF_WEAPON_INVIS ) );
        if ( pWatch )
        {
            pWatch->SetCloakRates();
        }
    }
    
    // Does anything they hold give them this gear?
    bool HasGear( CTFPlayer *pPlayer, KeyValues *kv, const char *pszGear )
    {
        CUtlVector< CUtlString > &tags = m_Tags[ pPlayer->entindex() ];
        for ( int i = 0; i < tags.Count(); i++ )
        {
            KeyValues *pModifier = kv->FindKey( tags[i].Get() );
            if ( pModifier && FStrEq( pModifier->GetString( "grants" ), pszGear ) ) // if modifier wants to grant gear
            {
                return true;
            }
        }
        
        return false;
    }
    
    // Would this modifier do anything for them right now?
    bool CanOffer( CTFPlayer *pPlayer, KeyValues *kv, KeyValues *pModifier )
    {
        // Modifier that needs gear
        const char *pszNeeds = pModifier->GetString("needs");
        if ( pszNeeds[0] && !HasGear( pPlayer, kv, pszNeeds ) )
        {
            return false;
        }
        
        // Modifier only if player doesn't own gear
        const char *pszWithout = pModifier->GetString("only_without");
        if ( pszWithout[0] && HasGear( pPlayer, kv, pszWithout ) )
        {
            return false;
        }
        
        // Never offer a Unique already held by player
        if ( FStrEq( pModifier->GetString( "rarity" ), "unique" ) && HasModifier( pPlayer, pModifier->GetName() ) )
        {
            return false;
        }
        
        // Can be Offered!
        return true;
    }
    
    void RemoveUnique( CTFPlayer *pPlayer, KeyValues *kv, const char *pszSlot )
    {
        CUtlVector< CUtlString > &tags = m_Tags[ pPlayer->entindex() ];
        for (int i = tags.Count() - 1; i >= 0; i--)
        {
            KeyValues *pModifier = kv->FindKey( tags[i].Get() );
            
            // Check if we already have a unique of an identical slot (gear)
            if ( pModifier && FStrEq( pModifier->GetString("rarity"), "unique" ) && FStrEq( pModifier->GetString( "slot" ), pszSlot ) )
            {
                tags.Remove(i);
            }
        }
    }
    
    bool AddModifier(CTFPlayer *pPlayer, const char *pszTag)
    {
        KeyValuesAD kv("SpyModifiers");
        if ( !kv->LoadFromFile( filesystem, MODIFIER_FILE, "GAME" ) || !kv->FindKey( pszTag ) )
        {
            return false;
        }
        
        // Remove previous unique if applicable
        if ( FStrEq( kv->FindKey( pszTag )->GetString( "rarity" ), "unique" ) )
        {
            RemoveUnique( pPlayer, kv, kv->FindKey( pszTag )->GetString("slot") );
        }
        
        m_Tags[pPlayer->entindex()].AddToTail(pszTag);
        ApplyModifiers(pPlayer);
        
        // If it's a new gear, have TF2 hand everything out again.
        if ( kv->FindKey( pszTag )->GetString( "grants" )[0] )
        {
            pPlayer->Regenerate( false );
        }
        
        return true;
    }
    
    void GiveRandom( CTFPlayer *pPlayer, const char *pszRarity )
    {
        KeyValuesAD kv( "SpyModifiers" );
        if ( !kv->LoadFromFile( filesystem, MODIFIER_FILE, "GAME" ) )
        {
            return;
        }
        
        CUtlVector< KeyValues * > choices;
        FOR_EACH_TRUE_SUBKEY( kv, pModifier )
        {
            if ( FStrEq( pModifier->GetString( "rarity" ), pszRarity ) && CanOffer( pPlayer, kv, pModifier ) )
            {
                choices.AddToTail( pModifier );
            }
        }
        
        if (choices.Count() == 0)
        {
            return;
        }
        
        KeyValues *pPick = choices[ RandomInt( 0, choices.Count() - 1 ) ];
        AddModifier( pPlayer, pPick->GetName() );
        ClientPrint( pPlayer, HUD_PRINTCENTER, pPick->GetString( "name" ) );
    }
    
    void Clear( CTFPlayer *pPlayer )
    {
        m_Tags[ pPlayer->entindex() ].RemoveAll();
        ApplyModifiers( pPlayer );
        SpyArena_SetupSpy( pPlayer );   // takes the watch back
    }
    
    bool HasGear( CTFPlayer *pPlayer, const char *pszGear )
    {
        KeyValuesAD kv( "SpyModifiers" );
        return kv->LoadFromFile( filesystem, MODIFIER_FILE, "GAME" ) && HasGear( pPlayer, kv, pszGear );
    }
    
    bool HasModifier( CTFPlayer *pPlayer, const char *pszTag )
    {
        CUtlVector< CUtlString > &tags = m_Tags[ pPlayer->entindex() ];
        for ( int i = 0; i < tags.Count(); i++ )
        {
            if (tags[i] == pszTag)
            {
                return true;
            }
        }
        
        return false;
    }
 
private:
    
    CUtlVector< CUtlString > m_Tags[ MAX_PLAYERS + 1 ];   // a list of tags per player
};

static CSpyModifiers g_SpyModifiers;

bool SpyArena_HasModifier( CTFPlayer *pPlayer, const char *pszTag ) // public
{
    return g_SpyModifiers.HasModifier( pPlayer, pszTag );
}

// TODO Debug Command
CON_COMMAND_F( spy_give, "Give yourself a modifier", FCVAR_CHEAT )
{
    CTFPlayer *pPlayer = ToTFPlayer( UTIL_GetCommandClient() );
    if ( !pPlayer || args.ArgC() < 2 )
        return;
 
    if ( g_SpyModifiers.AddModifier( pPlayer, args[1] ) )
        Msg( "You now have %s\n", args[1] );
    else
        Msg( "No modifier called %s\n", args[1] );
}

void SpyArena_GiveRandom( CTFPlayer *pPlayer, const char *pszRarity ) { g_SpyModifiers.GiveRandom( pPlayer, pszRarity ); }

void SpyArena_ClearModifiers( CTFPlayer *pPlayer ) { g_SpyModifiers.Clear( pPlayer ); }

bool SpyArena_HasGear( CTFPlayer *pPlayer, const char *pszGear ) { return g_SpyModifiers.HasGear( pPlayer, pszGear ); }