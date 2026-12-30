// ================= Кубок Шторма: добыча, билеты, магазин, призы, кнопка =================
#define STORM_AUTO_CASE     7       // ID кейса "Авто-кейс 3.0" в твоём /case
#define STORM_TURBO_CASE    6       // ID кейса "Турбо" в твоём /case
#define STORM_REPEAT_XP     7500
#define DLG_STORM_SHOP      7710
#define DLG_STORM_BUY       7711
#define DLG_STORM_MODE      7712
#define DLG_STORM_RIBBON    7713

// режимы в порядке списка: дрифт, спринт, круг, круг и спринт на выбывание
new const StormMenuModes[] = {3, 1, 2, 4, 5};

// призы лидерам: тип, id, количество   (типы: 2 рубли, 3 BC, 4 кейс)
new const StormPrize[][3] =
{
    {3, 1, 1000}, {4, STORM_TURBO_CASE, 5}, {2, 1, 2000000},
    {3, 1, 500}, {2, 1, 1000000},
    {4, 2, 5}, {4, 3, 3}, {2, 1, 100000},
    {4, 2, 3}, {4, 3, 1}, {2, 1, 50000}
};
// магазин: тип, id, количество, цена в жетонах, лимит в неделю
new const StormShop[][5] =
{
    {4, STORM_TURBO_CASE, 1, 3000, 1},
    {21, 1, 30, 250, 1},
    {10, 1, 2000, 200, 2},
    {9, 2, 72, 135, 2},
    {4, 1, 3, 50, 5},
    {35, 1, 1, 50, 5},
    {11, 23, 1, 45, 5}
};
new const StormShopName[][] =
{
    "Кейс: Турбо", "Пыль x30", "2000 BP EXP", "VIP GOLD 72ч", "Ежедневный кейс x3", "Канистра с бензином", "Ремонтный комплект"
};

stock Storm_ItemName(type, internal, count, name[], size)
{
    switch(type)
    {
        case 1: format(name, size, "%d EXP", count);
        case 2: format(name, size, "%d руб", count);
        case 3: format(name, size, "%d BC", count);
        case 4: format(name, size, "Кейс x%d", count);
        case 5: format(name, size, "Транспорт");
        case 8: format(name, size, "X2 %d ч", count);
        case 9: format(name, size, "VIP %d ч", count);
        case 10: format(name, size, "%d BP", count);
        case 21: format(name, size, "Пыль %d", count);
        case 34: format(name, size, "Билет x%d", count);
        case 35: format(name, size, "Канистра");
        default: format(name, size, "Предмет");
    }
}

// записи добычи /reward с кейсом STORM_REWARD_CASE_ID
stock Storm_GetRewardInventoryData(itemid, name[], size, &type, &internal, &count, &rarity, &price)
{
    new i;
    rarity = 3;
    price = 0;
    if((i = itemid - 900001) >= 0 && i < sizeof StormSeasonAwards)
        type = StormSeasonAwards[i][1], internal = StormSeasonAwards[i][2], count = StormSeasonAwards[i][3], rarity = StormSeasonAwards[i][4];
    else if((i = itemid - 910001) >= 0 && i < sizeof StormWeeklyAwards)
        type = StormWeeklyAwards[i][1], internal = StormWeeklyAwards[i][2], count = StormWeeklyAwards[i][3], rarity = StormWeeklyAwards[i][4];
    else if((i = itemid - 920001) >= 0 && i < sizeof StormPrize)
        type = StormPrize[i][0], internal = StormPrize[i][1], count = StormPrize[i][2];
    else if((i = itemid - 930001) >= 0 && i < sizeof StormShop)
        type = StormShop[i][0], internal = StormShop[i][1], count = StormShop[i][2];
    else if(itemid == 940001)
        type = 4, internal = STORM_AUTO_CASE, count = 1;
    else return 0;
    Storm_ItemName(type, internal, count, name, size);
    return 1;
}

stock Storm_Affected(query[])
{
    new Cache:r = mysql_query(mysql, query, true);
    new ok = r != Cache:0 && mysql_errno(mysql) == 0 && cache_affected_rows() >= 1;
    if(r) cache_delete(r);
    return ok;
}

stock Storm_QueryInt(query[])
{
    new Cache:r = mysql_query(mysql, query, true), value;
    if(r != Cache:0 && mysql_errno(mysql) == 0 && cache_num_rows()) value = cache_get_row_int(0, 0);
    if(r) cache_delete(r);
    return value;
}

// ---------------- билеты гонщика ----------------
stock Storm_Tickets(playerid)
{
    new q[128];
    mysql_format(mysql, q, sizeof q, "SELECT amount FROM rame_storm_tickets WHERE account=%d", GetPlayerAccountID(playerid));
    return Storm_QueryInt(q);
}

stock Storm_AddTickets(playerid, amount)
{
    new q[200];
    mysql_format(mysql, q, sizeof q, "INSERT INTO rame_storm_tickets(account,amount) VALUES(%d,%d) ON DUPLICATE KEY UPDATE amount=amount+%d",
        GetPlayerAccountID(playerid), amount, amount);
    return StormWrite(q);
}

stock Storm_UseTicket(playerid)
{
    new q[128];
    mysql_format(mysql, q, sizeof q, "UPDATE rame_storm_tickets SET amount=amount-1 WHERE account=%d AND amount>0", GetPlayerAccountID(playerid));
    return Storm_Affected(q);
}

// раз в минуту: билет за каждый час в игре и раздача призов после сезона
forward Storm_Minute();
public Storm_Minute()
{
    new q[220];
    foreach(new p : Player)
    {
        if(!IsPlayerLogged(p)) continue;
        mysql_format(mysql, q, sizeof q, "INSERT INTO rame_storm_tickets(account,minutes) VALUES(%d,1) ON DUPLICATE KEY UPDATE minutes=minutes+1",
            GetPlayerAccountID(p));
        StormWrite(q);
        mysql_format(mysql, q, sizeof q, "UPDATE rame_storm_tickets SET amount=amount+1, minutes=0 WHERE account=%d AND minutes>=60",
            GetPlayerAccountID(p));
        if(Storm_Affected(q)) SendClientMessage(p, -1, "{FF4FA3}[Кубок Шторма] {FFFFFF}Вы получили билет гонщика за час в игре.");
    }
    if(gettime() >= STORM_END) Storm_Finish();
    return 1;
}

// каждые 7500 опыта после конца ленты - авто-кейс в добычу
stock Storm_CheckRepeat(playerid)
{
    new score[E_STORM_SCORE], q[200];
    if(!StormRead(playerid, STORM_PERIOD_SEASON, score)) return 0;
    new last = StormSeasonAwards[sizeof StormSeasonAwards - 1][0];
    for(new k = 1; k <= (score[stormXp] - last) / STORM_REPEAT_XP; k++)
    {
        if(g_PlayerRewardsCount[playerid] >= MAX_CASE_REWARDS) break;
        mysql_format(mysql, q, sizeof q, "INSERT IGNORE INTO rame_storm_claims(season,period,account,level) VALUES(%d,0,%d,%d)",
            STORM_SEASON, GetPlayerAccountID(playerid), 1000 + k);
        if(!Storm_Affected(q)) continue;
        AddPlayerCaseReward(playerid, STORM_REWARD_CASE_ID, 940001);
        SendClientMessage(playerid, -1, "{FF4FA3}[Кубок Шторма] {FFFFFF}Повторяющаяся награда в добыче: /reward");
    }
    return 1;
}

// ---------------- призы лидерам сезона ----------------
stock Storm_GiveTier(from, amount, const rewards[])
{
    new q[700];
    mysql_format(mysql, q, sizeof q,
        "UPDATE accounts a JOIN (SELECT account FROM rame_storm_scores WHERE season=%d AND period=0 AND rating>0 ORDER BY rating DESC, account LIMIT %d,%d) t ON t.account=a.id \
        SET a.case_rewards=IF(IFNULL(a.case_rewards,'')='','%e',CONCAT(a.case_rewards,',','%e'))",
        STORM_SEASON, from, amount, rewards, rewards);
    return StormWrite(q);
}

stock Storm_Finish()
{
    new q[200];
    mysql_format(mysql, q, sizeof q, "INSERT IGNORE INTO rame_storm_claims(season,period,account,level) VALUES(%d,-1,0,1)", STORM_SEASON);
    if(!Storm_Affected(q)) return 0;
    Storm_GiveTier(0, 400, "97:920001,97:920002,97:920003");
    Storm_GiveTier(400, 1000, "97:920004,97:920005");
    Storm_GiveTier(1400, 5000, "97:920006,97:920007,97:920008");
    Storm_GiveTier(6400, 20000, "97:920009,97:920010,97:920011");
    SendClientMessageToAll(-1, "{FF4FA3}[Кубок Шторма] {FFFFFF}Сезон завершён! Призы лидерам в добыче: /reward");
    return 1;
}

// ---------------- групповые гонки: 60 секунд после первого финиша ----------------
stock Storm_StartFinishTimer(mode)
{
    foreach(new p : Player)
    {
        if(gStormTrial[p][stCar] && gStormTrial[p][stGroup] && gStormTrial[p][stMode] == mode)
            ShowNotificationSile(p, 2, 8, -1, -1, "Лидер финишировал! У вас 60 секунд, иначе штраф.", "");
    }
    SetTimerEx("Storm_FinishTimeout", 60000, false, "ii", mode, gStormMatchSerial[mode]);
}

forward Storm_FinishTimeout(mode, serial);
public Storm_FinishTimeout(mode, serial)
{
    if(serial != gStormMatchSerial[mode]) return 1;
    new q[200];
    foreach(new p : Player)
    {
        if(!gStormTrial[p][stCar] || !gStormTrial[p][stGroup] || gStormTrial[p][stMode] != mode) continue;
        StormCloseTrial(p, true);
        mysql_format(mysql, q, sizeof q, "UPDATE rame_storm_scores SET rating=GREATEST(rating-10,0) WHERE season=%d AND period=0 AND account=%d",
            STORM_SEASON, GetPlayerAccountID(p));
        StormWrite(q);
        ShowNotificationSile(p, 2, 6, -1, -1, "Вы не успели финишировать. Штраф: -10 рейтинга.", "");
    }
    return 1;
}

// ---------------- магазин за жетоны гонщика ----------------
stock Storm_Bought(playerid, item)
{
    new q[200];
    mysql_format(mysql, q, sizeof q, "SELECT bought FROM rame_storm_shop WHERE season=%d AND period=%d AND account=%d AND item=%d",
        STORM_SEASON, StormPeriod(), GetPlayerAccountID(playerid), item);
    return Storm_QueryInt(q);
}

stock Storm_ShowShop(playerid)
{
    if(!IsPlayerLogged(playerid)) return 1;
    new score[E_STORM_SCORE], list[900], row[120], title[64];
    StormRead(playerid, STORM_PERIOD_SEASON, score);
    strcat(list, "Товар\tЦена\tДоступно\n", sizeof list);
    for(new i; i < sizeof StormShop; i++)
    {
        new left = StormShop[i][4] - Storm_Bought(playerid, i), price = StormShop[i][3], limit = StormShop[i][4];
        if(left < 0) left = 0;
        format(row, sizeof row, "%s\t%d жетонов\t%d из %d\n", StormShopName[i], price, left, limit);
        strcat(list, row, sizeof list);
    }
    format(title, sizeof title, "Магазин | Жетоны: %d", score[stormTokens]);
    Storm_CloseGui(playerid);
    ShowPlayerDialog(playerid, DLG_STORM_SHOP, DIALOG_STYLE_TABLIST_HEADERS, title, list, "Купить", "Назад");
    return 1;
}

stock Storm_Buy(playerid, item)
{
    if(!(0 <= item < sizeof StormShop) || gettime() >= STORM_END) return 0;
    if(Storm_Bought(playerid, item) >= StormShop[item][4])
        return SendClientMessage(playerid, -1, "Лимит этого товара на неделю исчерпан.");
    if(g_PlayerRewardsCount[playerid] >= MAX_CASE_REWARDS)
        return SendClientMessage(playerid, -1, "Добыча /reward заполнена.");
    new q[260], account = GetPlayerAccountID(playerid);
    mysql_format(mysql, q, sizeof q, "UPDATE rame_storm_scores SET tokens=tokens-%d WHERE season=%d AND period=0 AND account=%d AND tokens>=%d",
        StormShop[item][3], STORM_SEASON, account, StormShop[item][3]);
    if(!Storm_Affected(q)) return SendClientMessage(playerid, -1, "Не хватает жетонов гонщика.");
    if(!AddPlayerCaseReward(playerid, STORM_REWARD_CASE_ID, 930001 + item))
    {
        mysql_format(mysql, q, sizeof q, "UPDATE rame_storm_scores SET tokens=tokens+%d WHERE season=%d AND period=0 AND account=%d",
            StormShop[item][3], STORM_SEASON, account);
        return StormWrite(q);
    }
    mysql_format(mysql, q, sizeof q, "INSERT INTO rame_storm_shop(season,period,account,item,bought) VALUES(%d,%d,%d,%d,1) ON DUPLICATE KEY UPDATE bought=bought+1",
        STORM_SEASON, StormPeriod(), account, item);
    StormWrite(q);
    return SendClientMessage(playerid, -1, "{FF4FA3}[Кубок Шторма] {FFFFFF}Покупка помещена в добычу: /reward");
}

CMD:stormshop(playerid, params[])
{
    #pragma unused params
    return Storm_ShowShop(playerid);
}

// закрыть окно клиента, чтобы поверх него показать окно сервера
stock Storm_CloseGui(playerid)
{
    return StormSendPacketString(playerid, STORM_GUI, "{\"c\":1}");
}

stock Storm_ModeDialog(playerid)
{
    Storm_CloseGui(playerid);
    ShowPlayerDialog(playerid, DLG_STORM_MODE, DIALOG_STYLE_LIST, "Кубок Шторма | Выбери режим",
        "Дрифт\nСпринт\nКруг\nКруг на выбывание\nСпринт на выбывание", "Выбрать", "Назад");
    return 1;
}

stock Storm_RibbonDialog(playerid, bool:weekly)
{
    if(!IsPlayerLogged(playerid) || !gStormDbReady) return 1;
    new score[E_STORM_SCORE], period = weekly ? StormPeriod() : STORM_PERIOD_SEASON;
    StormRead(playerid, period, score);
    new q[200], bool:claimed[53];
    mysql_format(mysql, q, sizeof q, "SELECT level FROM rame_storm_claims WHERE season=%d AND period=%d AND account=%d",
        STORM_SEASON, period, GetPlayerAccountID(playerid));
    new Cache:rows = mysql_query(mysql, q, true);
    if(rows != Cache:0 && mysql_errno(mysql) == 0)
    {
        for(new i, n = cache_num_rows(); i < n; i++)
        {
            new level = cache_get_field_content_int(i, "level");
            if(1 <= level <= 52) claimed[level - 1] = true;
        }
    }
    if(rows) cache_delete(rows);

    new list[4096], row[128], item[48], title[80];
    new count = weekly ? sizeof StormWeeklyAwards : sizeof StormSeasonAwards;
    strcat(list, "Награда\tОпыт\tСтатус\n", sizeof list);
    for(new i; i < count; i++)
    {
        new need, type, internal, amount;
        if(weekly) need = StormWeeklyAwards[i][0], type = StormWeeklyAwards[i][1], internal = StormWeeklyAwards[i][2], amount = StormWeeklyAwards[i][3];
        else need = StormSeasonAwards[i][0], type = StormSeasonAwards[i][1], internal = StormSeasonAwards[i][2], amount = StormSeasonAwards[i][3];
        Storm_ItemName(type, internal, amount, item, sizeof item);
        format(row, sizeof row, "%d. %s\t%d\t%s\n", i + 1, item, need,
            claimed[i] ? ("{888888}получено") : (score[stormXp] >= need ? ("{66FF66}забрать") : ("{FF6666}закрыто")));
        strcat(list, row, sizeof list);
    }
    Storm_CloseGui(playerid);
    SetPVarInt(playerid, "StormRibbonWeekly", weekly);
    format(title, sizeof title, "%s | Ваш опыт: %d", weekly ? ("Награды недели") : ("Лента наград"), score[stormXp]);
    ShowPlayerDialog(playerid, DLG_STORM_RIBBON, DIALOG_STYLE_TABLIST_HEADERS, title, list, "Забрать", "Назад");
    return 1;
}

stock Storm_OnDialog(playerid, dialogid, response, listitem)
{
    if(dialogid == DLG_STORM_MODE)
    {
        if(response && 0 <= listitem < sizeof StormMenuModes) SetPVarInt(playerid, "StormMode", StormMenuModes[listitem] + 1);
        StormOpen(playerid);
        return 1;
    }
    if(dialogid == DLG_STORM_RIBBON)
    {
        if(!response) return StormOpen(playerid), 1;
        new bool:weekly = GetPVarInt(playerid, "StormRibbonWeekly") != 0;
        if(listitem >= 0) StormClaimReward(playerid, weekly, listitem + 1);
        Storm_RibbonDialog(playerid, weekly);
        return 1;
    }
    if(dialogid == DLG_STORM_SHOP)
    {
        if(!response) return StormOpen(playerid), 1;
        if(0 <= listitem < sizeof StormShop)
        {
            new text[160];
            SetPVarInt(playerid, "StormShopItem", listitem + 1);
            format(text, sizeof text, "Купить \"%s\" за %d жетонов?", StormShopName[listitem], StormShop[listitem][3]);
            ShowPlayerDialog(playerid, DLG_STORM_BUY, DIALOG_STYLE_MSGBOX, "Покупка", text, "Да", "Нет");
        }
        return 1;
    }
    if(dialogid == DLG_STORM_BUY)
    {
        new item = GetPVarInt(playerid, "StormShopItem") - 1;
        DeletePVar(playerid, "StormShopItem");
        if(response) Storm_Buy(playerid, item);
        Storm_ShowShop(playerid);
        return 1;
    }
    return 0;
}

// ---------------- кнопка на экране ----------------
new PlayerText:gStormButton[MAX_PLAYERS];
new bool:gStormButtonOn[MAX_PLAYERS];

stock Storm_ButtonShow(playerid)
{
    if(!IsPlayerLogged(playerid) || gStormButtonOn[playerid] || GetPVarInt(playerid, "StormButtonOff")) return 0;
    gStormButton[playerid] = CreatePlayerTextDraw(playerid, 464.0, 16.0, "~w~STORM~n~~p~~h~CUP");
    PlayerTextDrawLetterSize(playerid, gStormButton[playerid], 0.22, 1.25);
    PlayerTextDrawTextSize(playerid, gStormButton[playerid], 496.0, 30.0);
    PlayerTextDrawFont(playerid, gStormButton[playerid], 2);
    PlayerTextDrawColor(playerid, gStormButton[playerid], -1);
    PlayerTextDrawUseBox(playerid, gStormButton[playerid], 1);
    PlayerTextDrawBoxColor(playerid, gStormButton[playerid], 0x1D2340E6);
    PlayerTextDrawSetShadow(playerid, gStormButton[playerid], 0);
    PlayerTextDrawSetSelectable(playerid, gStormButton[playerid], 1);
    PlayerTextDrawShow(playerid, gStormButton[playerid]);
    gStormButtonOn[playerid] = true;
    SelectTextDraw(playerid, 0xFF4FA3FF);
    SendClientMessage(playerid, -1, "{FF4FA3}[Кубок Шторма] {FFFFFF}Кнопка STORM CUP включена (справа сверху). Обновить: /stormbtn");
    return 1;
}

// не зависит от спавна: раз в 3 секунды проверяет, что кнопка есть у вошедшего игрока
forward Storm_ButtonTick();
public Storm_ButtonTick()
{
    foreach(new p : Player)
    {
        if(!IsPlayerLogged(p)) continue;
        if(!gStormButtonOn[p]) Storm_ButtonShow(p);
        else PlayerTextDrawShow(p, gStormButton[p]);
    }
    return 1;
}

stock Storm_ButtonHide(playerid)
{
    if(!gStormButtonOn[playerid]) return 0;
    PlayerTextDrawDestroy(playerid, gStormButton[playerid]);
    gStormButtonOn[playerid] = false;
    return 1;
}

forward Storm_ButtonDelayed(playerid);
public Storm_ButtonDelayed(playerid)
{
    if(IsPlayerConnected(playerid)) Storm_ButtonShow(playerid);
    return 1;
}

stock Storm_OnClick(playerid, PlayerText:textid)
{
    if(!gStormButtonOn[playerid] || textid != gStormButton[playerid]) return 0;
    StormOpen(playerid);
    return 1;
}

CMD:stormbtn(playerid, params[])
{
    Storm_ButtonHide(playerid);
    if(!strcmp(params, "off", true) && strlen(params))
    {
        CancelSelectTextDraw(playerid);
        SetPVarInt(playerid, "StormButtonOff", 1);
        return SendClientMessage(playerid, -1, "Кнопка скрыта. Вернуть: /stormbtn");
    }
    DeletePVar(playerid, "StormButtonOff");
    if(!Storm_ButtonShow(playerid)) SendClientMessage(playerid, -1, "Сначала войдите в аккаунт.");
    return 1;
}

stock Storm_ExtraInit()
{
    StormWrite("CREATE TABLE IF NOT EXISTS rame_storm_tickets(account INT NOT NULL PRIMARY KEY, amount INT NOT NULL DEFAULT 0, minutes INT NOT NULL DEFAULT 0) ENGINE=InnoDB");
    StormWrite("CREATE TABLE IF NOT EXISTS rame_storm_shop(season INT NOT NULL, period INT NOT NULL, account INT NOT NULL, item INT NOT NULL, bought INT NOT NULL DEFAULT 0, PRIMARY KEY(season,period,account,item)) ENGINE=InnoDB");
    SetTimer("Storm_Minute", 60000, true);
    SetTimer("Storm_ButtonTick", 3000, true);
}
