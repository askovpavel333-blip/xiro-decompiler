// ===== Награда за вход (7 дней) =====
#define STREAK_DIALOG (32700)
new g_StreakTimer[MAX_PLAYERS];
new bool:g_StreakShown[MAX_PLAYERS];
new bool:g_StreakTable;
new const g_StreakName[7][32] = {"100 доната", "5 000 000 руб.", "300 доната", "10 000 000 руб.", "500 доната", "Скин ID 125", "Машина ID 759"};

stock Streak_Reset(playerid)
{
    if(g_StreakTimer[playerid]) KillTimer(g_StreakTimer[playerid]);
    g_StreakTimer[playerid] = 0;
    g_StreakShown[playerid] = false;
}

stock Streak_OnSpawn(playerid)
{
    if(g_StreakShown[playerid] || !IsPlayerLogged(playerid)) return 0;
    g_StreakShown[playerid] = true;
    SendClientMessage(playerid, 0xFFCC00FF, "| {FFFFFF}Ежедневная награда за вход: введите {FFCC00}/fy");
    g_StreakTimer[playerid] = SetTimerEx("Streak_AutoOpen", 5000, false, "i", playerid);
    return 1;
}

// раз в секунду: ловит вход, даже если OnPlayerSpawn не сработал после авторизации
forward Streak_Tick();
public Streak_Tick()
{
    for(new i = GetPlayerPoolSize(); i >= 0; i--)
    {
        if(!IsPlayerConnected(i) || g_StreakShown[i] || !IsPlayerLogged(i)) continue;
        new status = GetPlayerState(i);
        if(status == PLAYER_STATE_ONFOOT || status == PLAYER_STATE_DRIVER
            || status == PLAYER_STATE_PASSENGER || status == PLAYER_STATE_SPAWNED) Streak_OnSpawn(i);
    }
    return 1;
}

forward Streak_AutoOpen(playerid);
public Streak_AutoOpen(playerid)
{
    g_StreakTimer[playerid] = 0;
    if(IsPlayerConnected(playerid) && IsPlayerLogged(playerid)) Streak_Show(playerid);
}

stock bool:Streak_GiveCar(playerid, modelid)
{
    if(GetPlayerOwnableCars(playerid) + 1 > GetPlayerCarSlots(playerid)) return false;
    new idx = GetFreeOwnableCarID();
    if(idx == -1) return false;
    new Float:x, Float:y, Float:z, Float:a, query[256];
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    mysql_format(mysql, query, sizeof query, "INSERT INTO ownable_cars (owner_id,model_id,color_1,color_2,pos_x,pos_y,pos_z,angle,create_time) VALUES (%d,%d,1,1,'%f','%f','%f','%f',%d)",
        GetPlayerAccountID(playerid), modelid, x, y, z, a, gettime());
    new Cache:result = mysql_query(mysql, query, true);
    if(mysql_errno())
    {
        cache_delete(result);
        return false;
    }
    SetOwnableCarData(idx, OC_SQL_ID, cache_insert_id());
    cache_delete(result);
    SetOwnableCarData(idx, OC_OWNER_ID, GetPlayerAccountID(playerid));
    SetOwnableCarData(idx, OC_MODEL_ID, modelid);
    SetOwnableCarData(idx, OC_COLOR_1, 1);
    SetOwnableCarData(idx, OC_COLOR_2, 1);
    SetOwnableCarData(idx, OC_POS_X, x);
    SetOwnableCarData(idx, OC_POS_Y, y);
    SetOwnableCarData(idx, OC_POS_Z, z);
    SetOwnableCarData(idx, OC_ANGLE, a);
    strmid(g_ownable_car[idx][OC_NUMBER], "------", 0, 8, 8);
    SetOwnableCarData(idx, OC_ALARM, false);
    SetOwnableCarData(idx, OC_KEY_IN, false);
    SetOwnableCarData(idx, OC_CREATE, gettime());
    format(g_ownable_car[idx][OC_OWNER_NAME], 21, GetPlayerNameEx(playerid));
    return true;
}

stock bool:Streak_Give(playerid, day)
{
    switch(day)
    {
        case 1: GivePlayerDonateRub(playerid, 100, "Награда за вход", true, true);
        case 2: return (GivePlayerMoneyEx(playerid, 5000000, "Награда за вход", true, true) != -1);
        case 3: GivePlayerDonateRub(playerid, 300, "Награда за вход", true, true);
        case 4: return (GivePlayerMoneyEx(playerid, 10000000, "Награда за вход", true, true) != -1);
        case 5: GivePlayerDonateRub(playerid, 500, "Награда за вход", true, true);
        case 6:
        {
            if(!Inventory11_CanAddItemWeight(playerid, 134, 1)) return false;
            return Inventory11_AddSkinToInventory(playerid, 125, 125);
        }
        case 7: return Streak_GiveCar(playerid, 759);
    }
    return true;
}

stock Streak_Show(playerid)
{
    new query[192], day, last, today = (gettime() + 3 * 3600) / 86400; // сутки по МСК
    if(!g_StreakTable)
    {
        mysql_query(mysql, "CREATE TABLE IF NOT EXISTS login_streak (account_id INT PRIMARY KEY, day INT NOT NULL, last_day INT NOT NULL)", false);
        g_StreakTable = true;
    }
    mysql_format(mysql, query, sizeof query, "SELECT day,last_day FROM login_streak WHERE account_id=%d", GetPlayerAccountID(playerid));
    new Cache:r = mysql_query(mysql, query);
    if(mysql_errno()) { cache_delete(r); return SendClientMessage(playerid, 0xFF3333FF, "Награды временно недоступны (ошибка базы)."); }
    if(cache_num_rows())
    {
        day = cache_get_field_content_int(0, "day");
        last = cache_get_field_content_int(0, "last_day");
    }
    cache_delete(r);

    new status[128];
    if(last == today) format(status, sizeof status, "{AAAAAA}Награда за сегодня уже получена.");
    else
    {
        new next = (last == today - 1) ? (day % 7 + 1) : 1;
        if(Streak_Give(playerid, next))
        {
            day = next;
            last = today;
            mysql_format(mysql, query, sizeof query, "REPLACE INTO login_streak (account_id,day,last_day) VALUES (%d,%d,%d)", GetPlayerAccountID(playerid), day, today);
            mysql_query(mysql, query, false);
            format(status, sizeof status, "{66CC33}Вы получили: %s", g_StreakName[day - 1]);
        }
        else
        {
            day = next - 1;
            format(status, sizeof status, "{FF5533}Не выдано: освободите слот (авто/инвентарь) и введите /fy");
        }
    }

    new body[900], row[96];
    format(body, sizeof body, "{FFCC00}Серия входов: %d из 7\n\n", day);
    for(new i; i < 7; i++)
    {
        format(row, sizeof row, "%sДень %d: %s%s\n", (i < day) ? ("{66CC33}") : ("{FFFFFF}"), i + 1, g_StreakName[i], (i < day) ? (" [получено]") : (""));
        strcat(body, row);
    }
    strcat(body, "\n");
    strcat(body, status);
    strcat(body, "\n{888888}Пропустишь день - серия начнётся заново.");
    return Dialog(playerid, STREAK_DIALOG, DIALOG_STYLE_MSGBOX, "Награда за вход", body, "Закрыть", "");
}

CMD:fy(playerid, params[])
{
    if(!IsPlayerLogged(playerid)) return 1;
    return Streak_Show(playerid);
}

