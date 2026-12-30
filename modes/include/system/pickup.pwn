/*By Xiro

By Xiro */

#if defined _SYSTEM_PICKUP_FIX_NARICKOV
	#endinput
#endif
#define _SYSTEM_PICKUP_FIX_NARICKOV


#define GetPickupInfo(%0,%1)		g_pickup_info[%0][%1]
#define SetPickupInfo(%0,%1,%2)		g_pickup_info[%0][%1] = %2
#define ClearPickupInfo(%0)			g_pickup_info[%0] = g_pickup_default_values
#define IsPickupExists(%0)			g_pickup_info[%0][P_CREATED]
#define IsValidPickupID(%0)			(0 <= %0 < MAX_PICKUPS)


#define PICKUP_ACTION_TYPE_NONE -1
#define PICKUP_ACTION_ID_NONE 	-1



forward OnPlayerPickUpPickupEx(playerid, pickupid, action_type, action_id);


enum E_PICKUP_STRUCT
{
	P_MODEL,
	P_TYPE, 
	Float: P_POS_X,
	Float: P_POS_Y,
	Float: P_POS_Z,
	P_VIRTUAL_WORLD,
	
	P_ACTION_TYPE,
	P_ACTION_ID,
	
	bool: P_CREATED
};
new g_pickup_info[MAX_PICKUPS][E_PICKUP_STRUCT];
new 
	g_pickup_default_values[E_PICKUP_STRUCT] = 
{
	0,
	0,
	0.0,
	0.0,
	0.0,
	0,
	PICKUP_ACTION_TYPE_NONE,
	PICKUP_ACTION_ID_NONE,
	false
};
new g_pickup_flood[MAX_PLAYERS] = {0, ...};
new g_pickup_last_id[MAX_PLAYERS] = {-1, ...};

stock n_CreatePickup(model, type, Float:X, Float:Y, Float:Z, Virtualworld, action_type = PICKUP_ACTION_TYPE_NONE, action_id = PICKUP_ACTION_ID_NONE)
{
	
	static n_pickupid = -1;
	n_pickupid = CreatePickup(model, type, X, Y, Z, Virtualworld);
	
	if(n_pickupid != -1)
	{
		SetPickupInfo(n_pickupid, P_MODEL, 	model);
		SetPickupInfo(n_pickupid, P_TYPE, 	type);
		
		SetPickupInfo(n_pickupid, P_POS_X, 	X);
		SetPickupInfo(n_pickupid, P_POS_Y, 	Y);
		SetPickupInfo(n_pickupid, P_POS_Z, 	Z);
		
		SetPickupInfo(n_pickupid, P_VIRTUAL_WORLD, Virtualworld);
		
		SetPickupInfo(n_pickupid, P_ACTION_TYPE, 	action_type);
		SetPickupInfo(n_pickupid, P_ACTION_ID, 		action_id);
		
		SetPickupInfo(n_pickupid, P_CREATED, true);

	}
	
	return n_pickupid; 
}
#if defined _ALS_CreatePickup
    #undef CreatePickup
#else
    #define _ALS_CreatePickup
#endif
#define CreatePickup n_CreatePickup

stock n_DestroyPickup(pickupid)
{
	if(IsPickupExists(pickupid))
	{
		ClearPickupInfo(pickupid);

	}
	return DestroyPickup(pickupid); 
}
#if defined _ALS_DestroyPickup
    #undef DestroyPickup
#else
    #define _ALS_DestroyPickup
#endif
#define DestroyPickup n_DestroyPickup

forward bool: IsInstantEntrancePickupAction(action_type);
public OnPlayerPickUpPickup(playerid, pickupid)
{
	new tick = GetTickCount();
	new action_type = PICKUP_ACTION_TYPE_NONE,
		action_id = PICKUP_ACTION_ID_NONE;

	if(IsValidPickupID(pickupid))
	{
		action_type = GetPickupInfo(pickupid, P_ACTION_TYPE);
		action_id = GetPickupInfo(pickupid, P_ACTION_ID);
	}

	new bool: instant_entrance = IsInstantEntrancePickupAction(action_type);
	if(g_pickup_last_id[playerid] == pickupid && g_pickup_flood[playerid] > tick) return 1;

	g_pickup_last_id[playerid] = pickupid;
	g_pickup_flood[playerid] = tick + (instant_entrance ? 150 : 10000);
	return OnPlayerPickUpPickupEx(playerid, pickupid, action_type, action_id);
}

public OnGameModeInit()
{
    print("\n");
    print("=====================================\n");
    print("Pickup Processor loaded.\n");
    print("            Version:  1.1.3\n");
    print("       By Xiro\n");
    print("=====================================\n");
    
    for(new idx = 0; idx < MAX_PICKUPS; idx ++)
	{
		ClearPickupInfo(idx);
	}
	
#if defined n_OnGameModeInit
    n_OnGameModeInit();
#endif
    return 1;
}
#if defined _ALS_OnGameModeInit
    #undef OnGameModeInit
#else
    #define _ALS_OnGameModeInit
#endif
#define OnGameModeInit n_OnGameModeInit
#if defined n_OnGameModeInit
forward n_OnGameModeInit();
#endif  




new g_spawn_callback_tick[MAX_PLAYERS];
new g_spawn_request_block_tick[MAX_PLAYERS];

public OnPlayerConnect(playerid)
{
g_spawn_callback_tick[playerid] = 0;
g_spawn_request_block_tick[playerid] = 0;
g_pickup_last_id[playerid] = -1;
g_pickup_flood[playerid] = 0;
SetPVarInt(playerid, "player_state_pickup", false);

#if defined fixp_OnPlayerConnect
        return fixp_OnPlayerConnect(playerid);
    #else
        return 1;

    #endif
}
#if defined _ALS_OnPlayerConnect
    #undef OnPlayerConnect
#else
    #define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect fixp_OnPlayerConnect
#if defined fixp_OnPlayerConnect
    forward fixp_OnPlayerConnect(playerid);
#endif

public OnPlayerSpawn(playerid)
{
	    new now_tick = GetTickCount();
	    new delta_tick = now_tick - g_spawn_callback_tick[playerid];
	    if(g_spawn_callback_tick[playerid] != 0 && delta_tick >= 0 && delta_tick < 750 && !GetPVarInt(playerid, "admin_spawn_pending"))
    {
        printf("[SPAWN][DUP_CALLBACK] ignored player=%d dt=%d state=%d int=%d vw=%d",
            playerid, delta_tick, GetPlayerState(playerid), GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid));
        return 1;
    }
	    g_spawn_callback_tick[playerid] = now_tick;
	    if(GetPVarInt(playerid, "admin_spawn_pending")) SetPVarInt(playerid, "admin_spawn_pending", 2);
    if(GetPVarInt(playerid, "spawn_select_once") == 1)
        g_spawn_request_block_tick[playerid] = now_tick;

SetPVarInt(playerid, "player_state_pickup", false);

#if defined fixp_OnPlayerSpawn
        return fixp_OnPlayerSpawn(playerid);
    #else
        return 1;

    #endif
}
#if defined _ALS_OnPlayerSpawn
    #undef OnPlayerSpawn
#else
    #define _ALS_OnPlayerSpawn
#endif
#define OnPlayerSpawn fixp_OnPlayerSpawn
#if defined fixp_OnPlayerSpawn
    forward fixp_OnPlayerSpawn(playerid);
#endif

/*By Xiro

By Xiro */

/*By Xiro

By Xiro */

#if defined _SYSTEM_PICKUP_FIX_NARICKOV
	#endinput
#endif
#define _SYSTEM_PICKUP_FIX_NARICKOV


#define GetPickupInfo(%0,%1)		g_pickup_info[%0][%1]
#define SetPickupInfo(%0,%1,%2)		g_pickup_info[%0][%1] = %2
#define ClearPickupInfo(%0)			g_pickup_info[%0] = g_pickup_default_values
#define IsPickupExists(%0)			g_pickup_info[%0][P_CREATED]
#define IsValidPickupID(%0)			(0 <= %0 < MAX_PICKUPS)


#define PICKUP_ACTION_TYPE_NONE -1
#define PICKUP_ACTION_ID_NONE 	-1



forward OnPlayerPickUpPickupEx(playerid, pickupid, action_type, action_id);


enum E_PICKUP_STRUCT
{
	P_MODEL,
	P_TYPE, 
	Float: P_POS_X,
	Float: P_POS_Y,
	Float: P_POS_Z,
	P_VIRTUAL_WORLD,
	
	P_ACTION_TYPE,
	P_ACTION_ID,
	
	bool: P_CREATED
};
new g_pickup_info[MAX_PICKUPS][E_PICKUP_STRUCT];
new 
	g_pickup_default_values[E_PICKUP_STRUCT] = 
{
	0,
	0,
	0.0,
	0.0,
	0.0,
	0,
	PICKUP_ACTION_TYPE_NONE,
	PICKUP_ACTION_ID_NONE,
	false
};
new g_pickup_flood[MAX_PLAYERS] = {0, ...};
new g_pickup_last_id[MAX_PLAYERS] = {-1, ...};

stock n_CreatePickup(model, type, Float:X, Float:Y, Float:Z, Virtualworld, action_type = PICKUP_ACTION_TYPE_NONE, action_id = PICKUP_ACTION_ID_NONE)
{
	
	static n_pickupid = -1;
	n_pickupid = CreatePickup(model, type, X, Y, Z, Virtualworld);
	
	if(n_pickupid != -1)
	{
		SetPickupInfo(n_pickupid, P_MODEL, 	model);
		SetPickupInfo(n_pickupid, P_TYPE, 	type);
		
		SetPickupInfo(n_pickupid, P_POS_X, 	X);
		SetPickupInfo(n_pickupid, P_POS_Y, 	Y);
		SetPickupInfo(n_pickupid, P_POS_Z, 	Z);
		
		SetPickupInfo(n_pickupid, P_VIRTUAL_WORLD, Virtualworld);
		
		SetPickupInfo(n_pickupid, P_ACTION_TYPE, 	action_type);
		SetPickupInfo(n_pickupid, P_ACTION_ID, 		action_id);
		
		SetPickupInfo(n_pickupid, P_CREATED, true);

	}
	
	return n_pickupid; 
}
#if defined _ALS_CreatePickup
    #undef CreatePickup
#else
    #define _ALS_CreatePickup
#endif
#define CreatePickup n_CreatePickup

stock n_DestroyPickup(pickupid)
{
	if(IsPickupExists(pickupid))
	{
		ClearPickupInfo(pickupid);

	}
	return DestroyPickup(pickupid); 
}
#if defined _ALS_DestroyPickup
    #undef DestroyPickup
#else
    #define _ALS_DestroyPickup
#endif
#define DestroyPickup n_DestroyPickup

forward bool: IsInstantEntrancePickupAction(action_type);
public OnPlayerPickUpPickup(playerid, pickupid)
{
	new tick = GetTickCount();
	new action_type = PICKUP_ACTION_TYPE_NONE,
		action_id = PICKUP_ACTION_ID_NONE;

	if(IsValidPickupID(pickupid))
	{
		action_type = GetPickupInfo(pickupid, P_ACTION_TYPE);
		action_id = GetPickupInfo(pickupid, P_ACTION_ID);
	}

	new bool: instant_entrance = IsInstantEntrancePickupAction(action_type);
	if(g_pickup_last_id[playerid] == pickupid && g_pickup_flood[playerid] > tick) return 1;

	g_pickup_last_id[playerid] = pickupid;
	g_pickup_flood[playerid] = tick + (instant_entrance ? 150 : 10000);
	return OnPlayerPickUpPickupEx(playerid, pickupid, action_type, action_id);
}

public OnGameModeInit()
{
    print("\n");
    print("=====================================\n");
    print("Pickup Processor loaded.\n");
    print("            Version:  1.1.3\n");
    print("       By Xiro\n");
    print("=====================================\n");
    
    for(new idx = 0; idx < MAX_PICKUPS; idx ++)
	{
		ClearPickupInfo(idx);
	}
	
#if defined n_OnGameModeInit
    n_OnGameModeInit();
#endif
    return 1;
}
#if defined _ALS_OnGameModeInit
    #undef OnGameModeInit
#else
    #define _ALS_OnGameModeInit
#endif
#define OnGameModeInit n_OnGameModeInit
#if defined n_OnGameModeInit
forward n_OnGameModeInit();
#endif  




new g_spawn_callback_tick[MAX_PLAYERS];
new g_spawn_request_block_tick[MAX_PLAYERS];

public OnPlayerConnect(playerid)
{
g_spawn_callback_tick[playerid] = 0;
g_spawn_request_block_tick[playerid] = 0;
g_pickup_last_id[playerid] = -1;
g_pickup_flood[playerid] = 0;
SetPVarInt(playerid, "player_state_pickup", false);

#if defined fixp_OnPlayerConnect
        return fixp_OnPlayerConnect(playerid);
    #else
        return 1;

    #endif
}
#if defined _ALS_OnPlayerConnect
    #undef OnPlayerConnect
#else
    #define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect fixp_OnPlayerConnect
#if defined fixp_OnPlayerConnect
    forward fixp_OnPlayerConnect(playerid);
#endif

public OnPlayerSpawn(playerid)
{
	    new now_tick = GetTickCount();
	    new delta_tick = now_tick - g_spawn_callback_tick[playerid];
	    if(g_spawn_callback_tick[playerid] != 0 && delta_tick >= 0 && delta_tick < 750 && !GetPVarInt(playerid, "admin_spawn_pending"))
    {
        printf("[SPAWN][DUP_CALLBACK] ignored player=%d dt=%d state=%d int=%d vw=%d",
            playerid, delta_tick, GetPlayerState(playerid), GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid));
        return 1;
    }
	    g_spawn_callback_tick[playerid] = now_tick;
	    if(GetPVarInt(playerid, "admin_spawn_pending")) SetPVarInt(playerid, "admin_spawn_pending", 2);
    if(GetPVarInt(playerid, "spawn_select_once") == 1)
        g_spawn_request_block_tick[playerid] = now_tick;

SetPVarInt(playerid, "player_state_pickup", false);

#if defined fixp_OnPlayerSpawn
        return fixp_OnPlayerSpawn(playerid);
    #else
        return 1;

    #endif
}
#if defined _ALS_OnPlayerSpawn
    #undef OnPlayerSpawn
#else
    #define _ALS_OnPlayerSpawn
#endif
#define OnPlayerSpawn fixp_OnPlayerSpawn
#if defined fixp_OnPlayerSpawn
    forward fixp_OnPlayerSpawn(playerid);
#endif

/*By Xiro

By Xiro */

// === ЗАГЛУШКИ ДЛЯ pickup.pwn ===
public bool: IsInstantEntrancePickupAction(action_type)
{
    #pragma unused action_type
    return false;
}

public OnPlayerPickUpPickupEx(playerid, pickupid, action_type, action_id)
{
    #pragma unused playerid, pickupid, action_type, action_id
    return 0;
}
// ===============================