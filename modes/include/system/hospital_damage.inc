stock bool:Hospital_IsUsableSpawnSkin(skinid)
{
    
    
    if(skinid == 413) return false;
    return (skinid >= 0);
}

stock GetPlayerHospitalSpawnSkin(playerid)
{
    
    
    if(GetPlayerState(playerid) != PLAYER_STATE_NONE)
    {
        new live_skin = GetPlayerSkin(playerid);
        if(Hospital_IsUsableSpawnSkin(live_skin))
        {
            SetPVarInt(playerid, "hospital_spawn_skin", live_skin + 1);
            return live_skin;
        }
    }

    
    
    new saved_skin = GetPVarInt(playerid, "hospital_spawn_skin") - 1;
    if(saved_skin >= 0 && Hospital_IsUsableSpawnSkin(saved_skin))
        return saved_skin;

    new account_skin = GetPlayerSkinEx(playerid);
    if(Hospital_IsUsableSpawnSkin(account_skin))
    {
        SetPVarInt(playerid, "hospital_spawn_skin", account_skin + 1);
        return account_skin;
    }

    
    new fallback_skin = reg_skin_data[GetPlayerSex(playerid)][0];
    SetPVarInt(playerid, "hospital_spawn_skin", fallback_skin + 1);
    printf("[HOSPITAL][SKIN] invalid account skin=%d player=%d, temporary fallback=%d", account_skin, playerid, fallback_skin);
    return fallback_skin;
}

stock SetPlayerHospitalSpawnInit(playerid)
{
    new room = GetPVarInt(playerid, "hospital_spawn_room") - 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn)
    {
        room = random(sizeof g_hospital_death_spawn);
        SetPVarInt(playerid, "hospital_spawn_room", room + 1);
    }

    if(GetPVarInt(playerid, "hospital_death_load"))
    {
        SetPlayerInterior(playerid, 1);
        SetPlayerVirtualWorld(playerid, 0);
        SetSpawnInfo(playerid, 0, GetPlayerHospitalSpawnSkin(playerid),
            g_hospital_death_spawn[room][0], g_hospital_death_spawn[room][1],
            g_hospital_death_spawn[room][2], g_hospital_death_spawn[room][3], 0, 0, 0, 0, 0, 0);
        return 1;
    }

    // Клиент подгружает интерьер только при переходе снаружи, поэтому спавн у входа (под экраном загрузки)
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetSpawnInfo(playerid, 0, GetPlayerHospitalSpawnSkin(playerid),
        -286.9034, 579.4, 12.1429, 354.4593, 0, 0, 0, 0, 0, 0);
    return 1;
}

stock HospitalSetPlayerPosition(playerid, room)
{
    if(room < 0 || room >= sizeof g_hospital_death_spawn) return 0;

    
    
    
    
    
    
    SetPlayerPos(playerid,
        g_hospital_death_spawn[room][0],
        g_hospital_death_spawn[room][1],
        g_hospital_death_spawn[room][2]);
    SetPlayerFacingAngle(playerid, g_hospital_death_spawn[room][3]);
    SetPlayerInterior(playerid, 1);
    SetPlayerVirtualWorld(playerid, 0);
    SetCameraBehindPlayer(playerid);
    Streamer_Update(playerid);
    SetPlayerHealthEx(playerid, 30.0);
    return 1;
}

stock HospitalPrimeInterior(playerid)
{
    
    
    
    SetPlayerPos(playerid, 1501.540039, 2489.010986, 2501.000000);
    SetPlayerFacingAngle(playerid, 360.0);
    SetPlayerInterior(playerid, 1);
    SetPlayerVirtualWorld(playerid, 0);
    SetCameraBehindPlayer(playerid);
    Streamer_Update(playerid);
    SetPlayerHealthEx(playerid, 30.0);
    return 1;
}




forward HospitalLoginSpawnGuard(playerid, token, session, pass);
public HospitalLoginSpawnGuard(playerid, token, session, pass)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_state") != 0) return 1;

    if(GetPlayerState(playerid) == PLAYER_STATE_NONE)
    {
        SetPlayerHospitalSpawnInit(playerid);
        SpawnPlayer(playerid);
    }
    else ApplyPlayerHospitalSpawn(playerid);

    if(pass < 3) SetTimerEx("HospitalLoginSpawnGuard", 3200, false, "iiii", playerid, token, session, pass + 1);
    return 1;
}

forward HospitalSpawnSync(playerid, room, token, session, stage);
public HospitalSpawnSync(playerid, room, token, session, stage)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;

    
    
    
    switch(stage)
    {
        case 1:
        {
            HospitalPrimeInterior(playerid);
            SetTimerEx("HospitalSpawnSync", 900, false, "iiiii", playerid, room, token, session, 2);
        }
        case 2:
        {
            HospitalSetPlayerPosition(playerid, room);
            SetTimerEx("HospitalSpawnSync", 1400, false, "iiiii", playerid, room, token, session, 3);
        }
        default:
        {
            HospitalSetPlayerPosition(playerid, room);
            SetPVarInt(playerid, "hospital_spawn_state", 2);
            TogglePlayerControllable(playerid, true);

            
            
            SRAdmin_OpenAfterSpawnSelection(playerid);

            
            SetTimerEx("HospitalSpawnLateGuard", 2500, false, "iiiii", playerid, room, token, session, 1);
        }
    }
    return 1;
}

forward HospitalSpawnLateGuard(playerid, room, token, session, pass);
public HospitalSpawnLateGuard(playerid, room, token, session, pass)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;

    new bool:wrong_world = (GetPlayerInterior(playerid) != 1 || GetPlayerVirtualWorld(playerid) != 0);
    new bool:wrong_pos = !IsPlayerInRangeOfPoint(playerid, 180.0, 1484.458862, 2494.261474, 2501.000000);

    if(wrong_world || wrong_pos)
    {
        TogglePlayerControllable(playerid, false);
        HospitalPrimeInterior(playerid);
        SetTimerEx("HospitalSpawnLateRoom", 700, false, "iiii", playerid, room, token, session);
    }
    else
    {
        
        
        SetPlayerInterior(playerid, 1);
        SetPlayerVirtualWorld(playerid, 0);
        Streamer_Update(playerid);
    }

    
    
    
    if(pass < 4)
    {
        SetTimerEx("HospitalSpawnLateGuard", 3000, false, "iiiii", playerid, room, token, session, pass + 1);
    }
    return 1;
}

forward HospitalSpawnLateRoom(playerid, room, token, session);
public HospitalSpawnLateRoom(playerid, room, token, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;

    HospitalSetPlayerPosition(playerid, room);
    SetPVarInt(playerid, "hospital_spawn_state", 2);
    TogglePlayerControllable(playerid, true);
    return 1;
}

// Чёрный экран на время перехода, чтобы улицу не было видно
new Text:g_hospital_load_bg, Text:g_hospital_load_text, bool:g_hospital_load_created;

stock HospitalLoadScreen(playerid, bool:show)
{
    if(!g_hospital_load_created)
    {
        g_hospital_load_created = true;
        g_hospital_load_bg = TextDrawCreate(-20.0, -20.0, "_");
        TextDrawLetterSize(g_hospital_load_bg, 0.0, 55.0);
        TextDrawTextSize(g_hospital_load_bg, 680.0, 0.0);
        TextDrawUseBox(g_hospital_load_bg, 1);
        TextDrawBoxColor(g_hospital_load_bg, 0x000000FF);

        g_hospital_load_text = TextDrawCreate(320.0, 210.0, "Loading...");
        TextDrawAlignment(g_hospital_load_text, 2);
        TextDrawLetterSize(g_hospital_load_text, 0.5, 2.0);
        TextDrawColor(g_hospital_load_text, 0xFFFFFFFF);
    }
    // Страховка: экран не может висеть дольше 9 секунд
    new watchdog = GetPVarInt(playerid, "hospital_watchdog");
    if(watchdog) KillTimer(watchdog);
    DeletePVar(playerid, "hospital_watchdog");
    if(show)
    {
        SetPVarInt(playerid, "hospital_watchdog", SetTimerEx("HospitalLoadWatchdog", GetPVarInt(playerid, "hospital_death_load") ? 16000 : 9000, false, "ii", playerid, mysql_race[playerid]));
        TextDrawShowForPlayer(playerid, g_hospital_load_bg);
        TextDrawShowForPlayer(playerid, g_hospital_load_text);
    }
    else
    {
        TextDrawHideForPlayer(playerid, g_hospital_load_bg);
        TextDrawHideForPlayer(playerid, g_hospital_load_text);
    }
    return 1;
}

forward HospitalDeathFinish(playerid, session);
public HospitalDeathFinish(playerid, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid) || mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return HospitalLoadScreen(playerid, false);

    // новый токен отменяет незавершённые переходы, затем переход начинается заново
    SetPVarInt(playerid, "hospital_spawn_token", GetPVarInt(playerid, "hospital_spawn_token") + 1);
    SetPVarInt(playerid, "hospital_spawn_state", 0);
    return ApplyPlayerHospitalSpawn(playerid);
}

forward HospitalLoadWatchdog(playerid, session);
public HospitalLoadWatchdog(playerid, session)
{
    if(!IsPlayerConnected(playerid) || mysql_race[playerid] != session) return 1;
    DeletePVar(playerid, "hospital_watchdog");
    DeletePVar(playerid, "hospital_death_load");
    TogglePlayerControllable(playerid, true);
    new state_now = GetPVarInt(playerid, "hospital_spawn_state");
    HospitalLoadScreen(playerid, false);
    if(GetPlayerData(playerid, P_HOSPITAL) && state_now != 2)
    {
        new text[96];
        format(text, sizeof text, "Больница: переход не завершился (этап %d)", state_now);
        SendClientMessage(playerid, 0xFF6600FF, text);
        SetPVarInt(playerid, "hospital_spawn_state", 2);
        SetPlayerPosEx(playerid, g_hospital_death_spawn[0][0], g_hospital_death_spawn[0][1],
            g_hospital_death_spawn[0][2], g_hospital_death_spawn[0][3], 1, 0);
    }
    return 1;
}

stock HospitalPutInRoom(playerid)
{
    new room = GetPVarInt(playerid, "hospital_spawn_room") - 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn) room = 0;
    SetPlayerPosEx(playerid, g_hospital_death_spawn[room][0], g_hospital_death_spawn[room][1],
        g_hospital_death_spawn[room][2], g_hospital_death_spawn[room][3], 1, 0, false);
    return 1;
}

// Шаг = 0,5 сек. Игра после смерти сама возрождает персонажа ещё раз примерно через 7-8 сек,
// поэтому интерьер перезагружается сразу и повторно после этого возрождения
forward HospitalDeathStep(playerid, token, session, step);
public HospitalDeathStep(playerid, token, session, step)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session || GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL))
    {
        DeletePVar(playerid, "hospital_death_load");
        SetPVarInt(playerid, "hospital_spawn_state", 0);
        TogglePlayerControllable(playerid, true);
        return HospitalLoadScreen(playerid, false);
    }

    // выгрузка: высоко в небе без интерьера (под чёрным экраном), затем снова палата
    if(step == 2 || step == 16)
        SetPlayerPosEx(playerid, -286.9034, 579.4, 2701.0, 354.4593, 0, 0, false);
    else if(step == 1 || step == 5 || step == 18)
        HospitalPutInRoom(playerid);

    if(step >= 20)
    {
        HospitalPutInRoom(playerid);
        DeletePVar(playerid, "hospital_death_load");
        SetPVarInt(playerid, "hospital_spawn_state", 2);
        SetPlayerHealthEx(playerid, 30.0);
        TogglePlayerControllable(playerid, true);
        HospitalLoadScreen(playerid, false);
        SetTimerEx("HospitalDeathGuard", 1000, false, "iiii", playerid, token, session, 1);
        return 1;
    }

    // первый экран снимаем через 3,5 сек, второй короткий закрывает повторное возрождение игры
    if(step == 7)
    {
        SetPlayerHealthEx(playerid, 30.0);
        HospitalLoadScreen(playerid, false);
    }
    else if(step == 14) HospitalLoadScreen(playerid, true);

    TogglePlayerControllable(playerid, step >= 7 && step < 14);
    SetTimerEx("HospitalDeathStep", 500, false, "iiii", playerid, token, session, step + 1);
    return 1;
}

// Если игра сбросила интерьер уже после загрузки, перезагружаем один раз
forward HospitalDeathGuard(playerid, token, session, pass);
public HospitalDeathGuard(playerid, token, session, pass)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session || GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;

    if(GetPlayerInterior(playerid) != 1 && !GetPVarInt(playerid, "hospital_reload_once"))
    {
        SetPVarInt(playerid, "hospital_reload_once", 1);
        SetPVarInt(playerid, "hospital_death_load", 1);
        SetPVarInt(playerid, "hospital_spawn_state", 1);
        HospitalLoadScreen(playerid, true);
        return HospitalDeathStep(playerid, token, session, 15);
    }
    if(pass < 12) SetTimerEx("HospitalDeathGuard", 1000, false, "iiii", playerid, token, session, pass + 1);
    return 1;
}

stock ApplyPlayerHospitalSpawn(playerid)
{
    SetPlayerSkin(playerid, GetPlayerHospitalSpawnSkin(playerid));
    if(GetPVarInt(playerid, "hospital_death_load")) return 1; // палату грузит HospitalDeathStep
    if(GetPVarInt(playerid, "hospital_spawn_state") == 1) return 1; // переход уже идёт

    new token = GetPVarInt(playerid, "hospital_spawn_token");
    if(token <= 0)
    {
        token = 1;
        SetPVarInt(playerid, "hospital_spawn_token", token);
    }
    SetPVarInt(playerid, "hospital_spawn_state", 1);
    SetPlayerHealthEx(playerid, 30.0);
    HospitalLoadScreen(playerid, true);
    SetPlayerPosEx(playerid, -286.9034, 579.4, 12.1429, 354.4593, 0, 0);
    SetTimerEx("HospitalEnterByDoor", 1500, false, "iii", playerid, token, mysql_race[playerid]);
    return 1;
}

forward HospitalEnterByDoor(playerid, token, session);
public HospitalEnterByDoor(playerid, token, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session || GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL))
    {
        SetPVarInt(playerid, "hospital_spawn_state", 0);
        return HospitalLoadScreen(playerid, false);
    }

    // тот же переход, что и через дверь больницы
    SetPlayerPosEx(playerid, 1501.540039, 2489.010986, 2501.000000, 360.0, 1, 0);
    SetTimerEx("HospitalEnterRoom", 2000, false, "iii", playerid, token, session);
    return 1;
}

forward HospitalEnterRoom(playerid, token, session);
public HospitalEnterRoom(playerid, token, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session || GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;
    HospitalLoadScreen(playerid, false);
    if(!GetPlayerData(playerid, P_HOSPITAL))
    {
        SetPVarInt(playerid, "hospital_spawn_state", 0);
        return 1;
    }

    new room = GetPVarInt(playerid, "hospital_spawn_room") - 1;
    if(room < 0 || room >= sizeof g_hospital_death_spawn) room = 0;
    SetPlayerPosEx(playerid, g_hospital_death_spawn[room][0], g_hospital_death_spawn[room][1],
        g_hospital_death_spawn[room][2], g_hospital_death_spawn[room][3], 1, 0);
    SetPVarInt(playerid, "hospital_spawn_state", 2);
    SetPlayerHealthEx(playerid, 30.0);
    return 1;
}



stock Float:GetServerPlayerDamage(weaponid, Float:reported_damage)
{
    
    switch(weaponid)
    {
        case 0 .. 15:
        {
            if(reported_damage > 5.0 && reported_damage <= 25.0) return reported_damage;
            return 5.0;
        }
        case 16: return 75.0;
        case 18: return 75.0;
        case 22: return 25.0;
        case 23: return 10.0;
        case 24: return 45.0;
        case 25: return 40.0;
        case 26 .. 31: return 10.0;
        case 32: return 20.0;
        case 33, 34: return 45.0;
        case 35, 36: return 75.0;
        case 37: return 5.0;
        case 38: return 70.0;
        case 39: return 75.0;
        case 41: return 1.0;
        case 42: return 5.0;
    }

    if(reported_damage < 0.0) return 0.0;
    if(reported_damage > 75.0) return 75.0;
    return reported_damage;
}

forward HospitalDeathPositionGuard(playerid, token, session, pass);
public HospitalDeathPositionGuard(playerid, token, session, pass)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;

    
    
    if(GetPlayerState(playerid) != PLAYER_STATE_NONE)
    {
        new room = GetPVarInt(playerid, "hospital_spawn_room") - 1;
        if(room < 0 || room >= sizeof g_hospital_death_spawn)
        {
            SetPlayerHospitalSpawnInit(playerid);
            room = GetPVarInt(playerid, "hospital_spawn_room") - 1;
        }
        HospitalSetPlayerPosition(playerid, room);
        SetPVarInt(playerid, "hospital_spawn_state", 2);
        TogglePlayerControllable(playerid, true);
    }

    if(pass < 3)
        SetTimerEx("HospitalDeathPositionGuard", 700, false, "iiii", playerid, token, session, pass + 1);
    return 1;
}

forward HospitalDeathRespawn(playerid, token, session);
public HospitalDeathRespawn(playerid, token, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(!GetPlayerData(playerid, P_HOSPITAL)) return 1;
    if(GetPVarInt(playerid, "hospital_spawn_token") != token) return 1;

    SetPVarInt(playerid, "hospital_death_load", 1);
    SetPVarInt(playerid, "hospital_spawn_state", 1);
    DeletePVar(playerid, "hospital_reload_once");
    HospitalLoadScreen(playerid, true);
    SetPlayerHospitalSpawnInit(playerid);
    SpawnPlayer(playerid);
    SetTimerEx("HospitalDeathStep", 500, false, "iiii", playerid, token, session, 1);
    return 1;
}

new g_admin_health_sync_token[MAX_PLAYERS];

forward AdminHealthSync(playerid, token, session);
public AdminHealthSync(playerid, token, session)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    if(mysql_race[playerid] != session) return 1;
    if(g_admin_health_sync_token[playerid] != token) return 1;

    new Float:health = GetPlayerHealthEx(playerid);
    if(health < 0.0) health = 0.0;
    if(health > 100.0) health = 100.0;
    SetPlayerHealth(playerid, health);
    return 1;
}

stock SetAdminPlayerHealth(playerid, health)
{
    new Float:value = float(health);
    SetPlayerData(playerid, P_HEALTH, value);

    
    new token = ++g_admin_health_sync_token[playerid];
    SetPlayerHealth(playerid, value);
    SetTimerEx("AdminHealthSync", 100, false, "iii", playerid, token, mysql_race[playerid]);
    SetTimerEx("AdminHealthSync", 500, false, "iii", playerid, token, mysql_race[playerid]);
    return 1;
}




new g_damage_health_sync_token[MAX_PLAYERS];

forward DamageHealthResync(playerid, token, race);
public DamageHealthResync(playerid, token, race)
{
    if(playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if(mysql_race[playerid] != race) return 0;
    if(g_damage_health_sync_token[playerid] != token) return 0;
    if(!IsPlayerLogged(playerid)) return 0;

    new Float:hp = GetPlayerHealthEx(playerid);
    if(hp <= 0.0) return 0; 
    if(hp > 100.0) hp = 100.0;

    SetPlayerHealth(playerid, hp);
    return 1;
}

stock DamageHealthScheduleResync(playerid)
{
    if(playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;

    new token = ++g_damage_health_sync_token[playerid];
    if(token <= 0)
    {
        token = 1;
        g_damage_health_sync_token[playerid] = token;
    }

    SetTimerEx("DamageHealthResync", 70, false, "iii", playerid, token, mysql_race[playerid]);
    SetTimerEx("DamageHealthResync", 220, false, "iii", playerid, token, mysql_race[playerid]);
    return 1;
}





new g_damage_apply_tick[MAX_PLAYERS];
new g_damage_apply_issuer[MAX_PLAYERS] = {INVALID_PLAYER_ID, ...};
new g_damage_apply_weapon[MAX_PLAYERS];
new Float:g_damage_apply_amount[MAX_PLAYERS];

stock bool:DamageApply_IsDuplicate(playerid, issuerid, weaponid, Float:reported_damage)
{
    new now = GetTickCount();
    new elapsed = now - g_damage_apply_tick[playerid];
    if(elapsed >= 0 && elapsed <= 80 &&
       g_damage_apply_issuer[playerid] == issuerid &&
       g_damage_apply_weapon[playerid] == weaponid &&
       floatabs(g_damage_apply_amount[playerid] - reported_damage) < 0.01)
    {
        return true;
    }

    g_damage_apply_tick[playerid] = now;
    g_damage_apply_issuer[playerid] = issuerid;
    g_damage_apply_weapon[playerid] = weaponid;
    g_damage_apply_amount[playerid] = reported_damage;
    return false;
}

stock ApplyServerPlayerDamage(playerid, issuerid, Float:reported_damage, weaponid)
{
    if(playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if(issuerid == INVALID_PLAYER_ID || issuerid < 0 || issuerid >= MAX_PLAYERS || !IsPlayerConnected(issuerid)) return 0;
    if(playerid == issuerid || GetPVarInt(playerid, "agm")) return 0;
    if(reported_damage <= 0.0) return 0;
	if(DamageApply_IsDuplicate(playerid, issuerid, weaponid, reported_damage)) return 1;

    new Float:damage = GetServerPlayerDamage(weaponid, reported_damage);
    if(damage <= 0.0) return 0;

    AntiDM_OnHit(issuerid, playerid);

    new Float:armour;
    GetPlayerArmour(playerid, armour);

    if(armour > 0.0)
    {
        if(armour >= damage)
        {
            SetPlayerArmour(playerid, armour - damage);
            
            SetPlayerHealth(playerid, GetPlayerHealthEx(playerid));
            return 1;
        }
        damage -= armour;
        SetPlayerArmour(playerid, 0.0);
    }

    new Float:health = GetPlayerHealthEx(playerid);
    health -= damage;
    if(health < 0.0) health = 0.0;

    
    
    if(health <= 0.0)
    {
        SetPVarInt(playerid, "server_death_killer", issuerid + 1);
        SetPVarInt(playerid, "server_death_weapon", weaponid);
        SetPVarInt(playerid, "server_death_tick", GetTickCount());
    }

    SetPlayerHealthEx(playerid, health);
    if(health > 0.0) DamageHealthScheduleResync(playerid);
    return 1;
}




new g_damage_rpc_tick[MAX_PLAYERS];
new g_damage_rpc_target[MAX_PLAYERS];
new g_damage_rpc_weapon[MAX_PLAYERS];
new g_damage_rpc_bodypart[MAX_PLAYERS];
new g_damage_rpc_source[MAX_PLAYERS];
new Float:g_damage_rpc_amount[MAX_PLAYERS];

stock DamageRpc_ResetPlayer(playerid)
{
    g_damage_rpc_tick[playerid] = 0;
    g_damage_rpc_target[playerid] = INVALID_PLAYER_ID;
    g_damage_rpc_weapon[playerid] = -1;
    g_damage_rpc_bodypart[playerid] = -1;
    g_damage_rpc_source[playerid] = 0;
    g_damage_rpc_amount[playerid] = 0.0;
	g_damage_apply_tick[playerid] = 0;
	g_damage_apply_issuer[playerid] = INVALID_PLAYER_ID;
	g_damage_apply_weapon[playerid] = -1;
	g_damage_apply_amount[playerid] = 0.0;
    return 1;
}

stock bool:DamageRpc_IsImmediateDuplicate(playerid, targetid, weaponid, bodypart, Float:damage, source)
{
    new now = GetTickCount();
    new elapsed = now - g_damage_rpc_tick[playerid];
    if(g_damage_rpc_target[playerid] == targetid &&
       g_damage_rpc_weapon[playerid] == weaponid &&
       g_damage_rpc_bodypart[playerid] == bodypart &&
       floatabs(g_damage_rpc_amount[playerid] - damage) < 0.01 &&
       elapsed >= 0 &&
       ((g_damage_rpc_source[playerid] != source && elapsed <= 300) ||
        (g_damage_rpc_source[playerid] == source && elapsed <= 80)))
    {
        return true;
    }

    g_damage_rpc_tick[playerid] = now;
    g_damage_rpc_target[playerid] = targetid;
    g_damage_rpc_weapon[playerid] = weaponid;
    g_damage_rpc_bodypart[playerid] = bodypart;
    g_damage_rpc_amount[playerid] = damage;
    g_damage_rpc_source[playerid] = source;
    return false;
}

stock DamageRpc_Handle115(playerid, bool:take_damage, targetid, Float:damage, weaponid, bodypart, source)
{
    if(playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;

    
    
    if(take_damage) return 1;

    if(targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid)) return 0;
    if(targetid == playerid) return 0;
    if(damage <= 0.0) return 0;
    if(weaponid < 0 || weaponid > 54) return 0;
    if(bodypart < 0 || bodypart > 9) bodypart = 3;

    
    if(DamageRpc_IsImmediateDuplicate(playerid, targetid, weaponid, bodypart, damage, source)) return 1;

    return HandleServerTakeDamage(targetid, playerid, damage, weaponid, bodypart);
}

stock bool:MedBed_IsPlayerInHospitalArea(playerid)
{
    if(IsPlayerInRangeOfPoint(playerid, 150.0, 1484.458862, 2494.261474, 2501.000000)) return true;
    if(IsPlayerInRangeOfPoint(playerid, 70.0, 2035.7643, 1416.3625, 999.7344)) return true;
    if(FsinFull_IsPlayerInLazaret(playerid)) return true;
    return false;
}

stock GetNearestMedBed(playerid, Float:range = 2.7)
{
    for(new i; i < sizeof g_med_bed_pos; i++)
    {
        if(IsPlayerInRangeOfPoint(playerid, range, g_med_bed_pos[i][0], g_med_bed_pos[i][1], g_med_bed_pos[i][2])) return i;
    }
    return -1;
}

stock bool:IsMedBedDynamicArea(areaid)
{
    return (
        areaid == koika1 || areaid == koika2 || areaid == koika3 || areaid == koika4 ||
        areaid == koika5 || areaid == koika6 || areaid == koika7 || areaid == koika8 ||
        areaid == koika9 || areaid == koika10 || areaid == koika11 || areaid == koika12 ||
        areaid == koika13 || areaid == koika14 || areaid == koika15 || areaid == koika16 ||
        areaid == koika17 || areaid == koika18 || areaid == koika19 || areaid == koika20 ||
        areaid == koika21 || areaid == koika22 || areaid == koika23 || areaid == koika24 ||
        areaid == koika25 || areaid == koika26 || areaid == koika27 || areaid == koika28 ||
        areaid == koika29 || areaid == koika30 || areaid == koika31 || areaid == koika32 ||
        FsinFull_IsLazaretBedArea(areaid)
    );
}

stock ClearMedBed(playerid, bedid)
{
    if(!(0 <= bedid < sizeof g_med_bed_used)) return 0;

    if(GetPlayerData(playerid, P_OCCUPIED_BED) != -1)
    {
        SetPlayerData(playerid, P_OCCUPIED_BED, -1);
    }

    g_med_bed_used[bedid] = false;
    UpdateMedBed(bedid);
    return 1;
}

stock UpdateMedBed(bedid)
{
    if(!(0 <= bedid < sizeof g_med_bed_used)) return 0;
    new fmt_text[220];
    format(fmt_text, sizeof fmt_text,
        "{ffff00}« Свободная больничная койка »\n\n{ffff00}|{ffffff}Номер койки: {ffff00}%d\n{ffff00}|{ffffff}Пациент: {ffff00}отсутствует\n\n{ffffff}Подойдите ближе для взаимодействия\nс больничной койкой",
        bedid + 1);
    UpdateDynamic3DTextLabelText(g_med_bed_label[bedid], 0xFFFFFFEE, fmt_text);
    return 1;
}

stock MedBed_TryOccupy(playerid, bedid = -1)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 1;
    
    if(GetPlayerData(playerid, P_OCCUPIED_BED) != -1) return 1;
    if(!MedBed_IsPlayerInHospitalArea(playerid)) return 1;

    if(bedid < 0 || bedid >= sizeof g_med_bed_pos ||
       !IsPlayerInRangeOfPoint(playerid, 2.8, g_med_bed_pos[bedid][0], g_med_bed_pos[bedid][1], g_med_bed_pos[bedid][2]))
    {
        bedid = GetNearestMedBed(playerid, 2.8);
    }
    if(bedid == -1) return 1;

    if(GetPlayerHealthEx(playerid) >= 100.0)
        return SendClientMessage(playerid, 0xCECECEFF, "Вы не нуждаетесь в лечении");
    if(g_med_bed_used[bedid])
        return SendClientMessage(playerid, 0xCECECEFF, "Эта койка занята");

    SetPlayerData(playerid, P_OCCUPIED_BED, bedid);
    g_med_bed_used[bedid] = true;

    new fmt_msg[220];
    format(fmt_msg, sizeof fmt_msg,
        "{ffff00}« Занятая больничная койка »\n\n{ffff00}|{ffffff}Номер койки: {ffff00}%d\n{ffffff}Пациент: {ffff00}%s\n\n{ffffff}Подойдите ближе для взаимодействия\nс больничной койкой",
        bedid + 1, GetPlayerNameEx(playerid));
    UpdateDynamic3DTextLabelText(g_med_bed_label[bedid], 0xFFFFFFFF, fmt_msg);

    format(fmt_msg, sizeof fmt_msg,
        "Вы заняли койку №%d. Длительность лечения зависит от состояния здоровья", bedid + 1);
    SendClientMessage(playerid, 0x32a44bFF, fmt_msg);
    SendClientMessage(playerid, -1, "Чтобы выписаться из больницы необходимо пройти полный курс лечения");

    
    ShowNotificationNew(playerid, 3, 2, 0, 0, "Вы заняли больничную койку", "");
    return 1;
}

// Кнопка у койки: проверяем расстояние по таймеру, не полагаясь на динамические зоны
forward MedBedProximityTick();
public MedBedProximityTick()
{
    for(new playerid; playerid < MAX_PLAYERS; playerid++) MedBed_Check(playerid);
    return 1;
}

stock MedBed_Check(playerid)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 0;
    if(GetTickCount() - GetPVarInt(playerid, "medbed_check") < 400) return 0;
    SetPVarInt(playerid, "medbed_check", GetTickCount());
    if(GetPVarInt(playerid, "hospital_spawn_state") == 1) return 0;

    if(GetNearestMedBed(playerid, 3.2) == -1) DeletePVar(playerid, "medbed_dialog");

    new bedid = -1;
    if(!IsPlayerInAnyVehicle(playerid) && MedBed_IsPlayerInHospitalArea(playerid))
        bedid = GetNearestMedBed(playerid, 2.5);

    if(bedid != -1 && (!g_med_bed_used[bedid] || GetPlayerData(playerid, P_OCCUPIED_BED) == bedid))
    {
        SetPVarInt(playerid, "medbed_hint", 1);
        ToggleInteractionWindow(playerid, true);

        if(GetPlayerData(playerid, P_OCCUPIED_BED) == -1 && GetPVarInt(playerid, "medbed_dialog") != bedid + 1)
        {
            SetPVarInt(playerid, "medbed_dialog", bedid + 1);
            new text[96];
            format(text, sizeof text, "{FFFFFF}Больничная койка №%d\n\nЛечь на койку и начать лечение?", bedid + 1);
            ShowPlayerDialog(playerid, DIALOG_MED_BED, DIALOG_STYLE_MSGBOX, "Больница", text, "Лечь", "Отмена");
        }
    }
    else if(GetPVarInt(playerid, "medbed_hint"))
    {
        DeletePVar(playerid, "medbed_hint");
        ToggleInteractionWindow(playerid, false);
    }
    return 1;
}

// Запасной способ занять ближайшую койку
CMD:koika(playerid)
{
    if(GetNearestMedBed(playerid, 2.8) == -1) return SendClientMessage(playerid, 0xCECECEFF, "Рядом нет больничной койки");
    return MedBed_TryOccupy(playerid);
}

public: HospitalTreatment()
{
    for(new playerid; playerid < MAX_PLAYERS; playerid++)
    {
        if(!IsPlayerConnected(playerid)) continue;
        else if(!IsPlayerLogged(playerid)) continue;
        else if(GetPlayerData(playerid, P_OCCUPIED_BED) == -1) continue;
        if(!MedBed_IsPlayerInHospitalArea(playerid))
        {
            ClearMedBed(playerid, GetPlayerData(playerid, P_OCCUPIED_BED));
        }
					else
        {
            new Float:health = GetPlayerHealthEx(playerid);
            if(health >= 100.0) 
            {
                SendClientMessage(playerid, 0x32a44bFF, "Лечение завершено! Вы полностью здоровы.");
                ClearMedBed(playerid, GetPlayerData(playerid, P_OCCUPIED_BED));
            }
					else
            {
                
                new Float:newhealth = health + 3.0;
                if(newhealth > 100.0) newhealth = 100.0;
                
                GameTextForPlayer(playerid, "~g~~h~~h~+ 3 HP", 1000, 4);
                SetPlayerChatBubble(playerid, "+3 hp", 0x33CC33FF, 5.0, 1000);
                SetPlayerHealthEx(playerid, newhealth);
            }
        }
    }
    SetTimer("HospitalTreatment", (random(5) + 1) * 1000, false);
    return 1;
}



