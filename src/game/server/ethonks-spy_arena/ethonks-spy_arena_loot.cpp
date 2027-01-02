#include "cbase.h"
#include "tf_player.h"
#include "tf_gamerules.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "filesystem.h"
#include "fmtstr.h"
#include "ethonks-spy_arena.h"
#include "tier0/memdbgon.h"   // always last

static const char *LOOT_FILE = "scripts/ethonks-spy_arena/loot.txt";

extern ConVar tf_spy_cloak_regen_rate;
extern ConVar tf_spy_cloak_consume_rate;

class CSpyLoot : public CAutoGameSystemPerFrame, public CGameEventListener
{
    
public:
    
    CSpyLoot() : CAutoGameSystemPerFrame( "SpyLoot" ) {}
    
    virtual bool Init()
    {
        ListenForGameEvent( "arena_round_start" );
        return true;
    }
    
    virtual void LevelInitPreEntity()   // new map, so new match
    {
        m_iRound = 0;
        m_flNextDrop = 0.0f;
    }
    
    virtual void FireGameEvent( IGameEvent *pEvent )   // the fight begins
    {
        KeyValuesAD kv( "SpyLoot" );
        if ( !kv->LoadFromFile( filesystem, LOOT_FILE, "GAME" ) )
        {
            return;
        }
        
        // Set Round Values
        m_iRound++;
        m_flRoundStart = gpGlobals->curtime;
        m_flNextDrop = gpGlobals->curtime;  // first drop always happens at round start
        
        // Set Cloak Values
        tf_spy_cloak_regen_rate.SetValue( kv->GetFloat( "cloak_recharge", 3.3f ) );
        tf_spy_cloak_consume_rate.SetValue( 100.0f / MAX( kv->GetFloat( "cloak_seconds", 10.0f ), 0.1f ) );
        
        if ( kv->GetBool( "keep_between_rounds" ) )
        {
            return;
        }
        
        for ( int i = 1; i <= gpGlobals->maxClients; i++ )
        {
            CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByIndex( i ) );
            if ( pPlayer && pPlayer->IsAlive() )
            {
                SpyArena_ClearModifiers( pPlayer );
            }
        }
    }
    
    virtual void FrameUpdatePostEntityThink()
    {
        if ( m_flNextDrop == 0.0f || gpGlobals->curtime < m_flNextDrop )
        {
            return;
        }
        
        if ( TFGameRules()->State_Get() != GR_STATE_STALEMATE )   // Arena calls a fight a "stalemate"
        {
            m_flNextDrop = 0.0f;   // round over, stop dropping
            return;
        }
 
        KeyValuesAD kv( "SpyLoot" );
        if ( !kv->LoadFromFile( filesystem, LOOT_FILE, "GAME" ) )
        {
            return;
        }
        
        Drop( kv );
        m_flNextDrop += MAX( kv->GetFloat( "seconds_between_drops", 30.f ), 1.f );
    }
    
    KeyValues *FindOdds( KeyValues *kv )
    {
        KeyValues *pRounds = kv->FindKey( "rounds" );
        KeyValues *pRound = nullptr;
 
        // Round 5 isn't listed? Try 4, then 3...
        for ( int i = m_iRound; pRounds && i > 0 && !pRound; i-- )
        {
            pRound = pRounds->FindKey( CFmtStr( "%d", i ) );
        }
 
        if ( !pRound )
        {
            return nullptr;
        }
 
        // The last line we've already passed is the one in use.
        float flSeconds = gpGlobals->curtime - m_flRoundStart;
        KeyValues *pOdds = nullptr;
        FOR_EACH_TRUE_SUBKEY( pRound, pLine )
        {
            if ( atoi( pLine->GetName() ) <= flSeconds + 0.5f )
            {
                pOdds = pLine;
            }
        }
        return pOdds;
    }
 
    const char *RollRarity( KeyValues *pOdds )
    {
        float flTotal = 0.0f;
        FOR_EACH_VALUE( pOdds, pRarity )
        {
            flTotal += pRarity->GetFloat();
        }
        
        float flRoll = RandomFloat( 0.0f,flTotal );
        FOR_EACH_VALUE( pOdds, pRarity )
        {
            flRoll -= pRarity->GetFloat();
            if ( flRoll <= 0.0f )
                return pRarity->GetName();
        }
        return "common";
    }
 
    void Drop( KeyValues *kv )
    {
        KeyValues *pOdds = FindOdds( kv );
        if ( !pOdds )
        {
            return;
        }
 
        const char *pszRarity = RollRarity( pOdds );   // both players get the same rarity
        for ( int i = 1; i <= gpGlobals->maxClients; i++ )
        {
            CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByIndex( i ) );
            if ( pPlayer && pPlayer->IsAlive() )
            {
                SpyArena_GiveRandom( pPlayer, pszRarity );
            }
        }
    }
    
private:
    
    int m_iRound;
    float m_flRoundStart;
    float m_flNextDrop;   // 0 means nothing is coming
    
};

static CSpyLoot g_SpyLoot;