// Идея системы: @dev_thor. Переписано под дома мода.
#define ROB_MIN_LEVEL   5
#define ROB_COOLDOWN    2400    // 40 минут
#define ROB_MIN_MONEY   500
#define ROB_MAX_MONEY   1000
#define ROB_MAP_ICON    95

stock Rob_Nearest(playerid, &Float:dist)
{
    new house = -1;
    dist = 99999.0;
    for(new i; i < g_house_loaded; i++)
    {
        new Float:d = GetPlayerDistanceFromPoint(playerid,
            GetHouseData(i, H_POS_X), GetHouseData(i, H_POS_Y), GetHouseData(i, H_POS_Z));
        if(d < dist) dist = d, house = i;
    }
    return house;
}

forward Rob_HideIcon(playerid);
public Rob_HideIcon(playerid)
{
    if(IsPlayerConnected(playerid)) RemovePlayerMapIcon(playerid, ROB_MAP_ICON);
    return 1;
}

CMD:findhouse(playerid, params[])
{
    #pragma unused params
    if(!IsPlayerLogged(playerid)) return 1;
    new Float:dist, house = Rob_Nearest(playerid, dist);
    if(house == -1) return SendClientMessage(playerid, -1, "Дома не найдены!");
    SetPlayerMapIcon(playerid, ROB_MAP_ICON, GetHouseData(house, H_POS_X), GetHouseData(house, H_POS_Y),
        GetHouseData(house, H_POS_Z), 31, 0, MAPICON_GLOBAL);
    SetTimerEx("Rob_HideIcon", 60000, false, "i", playerid);
    return SendClientMessage(playerid, -1, "Ближайший дом отмечен на карте на 1 минуту.");
}

CMD:robhouse(playerid, params[])
{
    #pragma unused params
    if(!IsPlayerLogged(playerid)) return 1;
    if(GetPlayerLevel(playerid) < ROB_MIN_LEVEL)
        return SendClientMessage(playerid, -1, "Вы должны иметь минимум 5 уровень, чтобы грабить дома!");
    if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || GetPlayerVirtualWorld(playerid) || GetPlayerInterior(playerid))
        return SendClientMessage(playerid, -1, "Грабить можно только пешком у входа в дом.");

    new Float:dist, house = Rob_Nearest(playerid, dist);
    if(house == -1 || dist > 5.0)
        return SendClientMessage(playerid, -1, "Вы слишком далеко от дома, подойдите ближе! (/findhouse)");
    if(GetHouseData(house, H_OWNER_ID) == GetPlayerAccountID(playerid))
        return SendClientMessage(playerid, -1, "Нельзя грабить свой дом.");

    // КД привязан к аккаунту: перезаход его не сбрасывает
    new key[24], string[96];
    format(key, sizeof key, "rob_%d", GetPlayerAccountID(playerid));
    new left = GetSVarInt(key) - gettime();
    if(left > 0)
    {
        format(string, sizeof string, "Вы сможете ограбить дом через %d мин. %d сек.", left / 60, left % 60);
        return SendClientMessage(playerid, -1, string);
    }
    SetSVarInt(key, gettime() + ROB_COOLDOWN);

    new money = ROB_MIN_MONEY + random(ROB_MAX_MONEY - ROB_MIN_MONEY + 1);
    GivePlayerMoneyEx(playerid, money, "Ограбление дома");
    format(string, sizeof string, "Вы ограбили дом и получили %d рублей!", money);
    return SendClientMessage(playerid, -1, string);
}
