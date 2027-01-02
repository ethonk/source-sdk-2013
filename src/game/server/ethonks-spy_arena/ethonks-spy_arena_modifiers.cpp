#include "cbase.h"
#include "tf_player.h"
#include "tf_gamerules.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "filesystem.h"
#include "ethonks-spy_arena.h"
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
        // Load Modifiers
        KeyValuesAD kv("SpyModifiers");
        if (!kv->LoadFromFile(filesystem, MODIFIER_FILE, "GAME"))
        {
            return;
        }
        
        CUtlVector<CUtlString> &tags = m_Tags[pPlayer->entindex()];
        for (int i = 0; i < tags.Count(); i++)
        {
            KeyValues *pModifier = kv->FindKey(tags[i].Get());
            KeyValues *pAttributes = pModifier ? pModifier->FindKey("attributes") : nullptr;
            if (!pAttributes)
            {
                continue;
            }
            
            FOR_EACH_VALUE(pAttributes, pAttribute)
            {
                pPlayer->AddCustomAttribute( pAttribute->GetName(), pAttribute->GetFloat() );
            }
        }
        
        // Weapons remember old attribute values. Make them look again.
        TFGameRules()->FlushAllAttributeCaches();
    }
    
    bool AddModifier(CTFPlayer *pPlayer, const char *pszTag)
    {
        KeyValuesAD kv("SpyModifiers");
        if ( !kv->LoadFromFile( filesystem, MODIFIER_FILE, "GAME" ) || !kv->FindKey( pszTag ) )
        {
            return false;
        }
        
        m_Tags[pPlayer->entindex()].AddToTail(pszTag);
        ApplyModifiers(pPlayer);
        return true;
    }
 
private:
    
    CUtlVector< CUtlString > m_Tags[ MAX_PLAYERS + 1 ];   // a list of tags per player
};

static CSpyModifiers g_SpyModifiers;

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