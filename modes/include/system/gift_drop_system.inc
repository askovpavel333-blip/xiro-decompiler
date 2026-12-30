#if defined _gift_drop_system_included
    #endinput
#endif
#define _gift_drop_system_included

// ==================================================================
//                   СИСТЕМА ПРАЗДНИЧНЫХ ПОДАРКОВ (GIFT DROP)
// ==================================================================
// Логика:
//   - Оригинальные 13 позиций и модель 19056 (CreateDynamicObject)
//   - Авто-подбор при входе в зону подарка (интервал 200 мс)
//   - Кнопка TD + KEY_YES/ACTION как fallback
//   - Тайминг: каждый час 05:00–23:00, длительность 15 минут
//   - Лимит: 5 подарков на игрока за волну (сброс по окончании)
//   - Возрождение подарка: 5 секунд
//   - Кулдаун на игрока: 3 секунды
//   - Награды: Деньги / Донат / Скин / Авто
// ==================================================================

#define GIFT_DROP_COUNT               (13)
#define GIFT_DROP_LIMIT               (5)
#define GIFT_DROP_DURATION_MS         (15 * 60 * 1000)
#define GIFT_DROP_RESPAWN_MS          (5000)
#define GIFT_DROP_PLAYER_CD           (3)
#define GIFT_DROP_COLOR               (0xE0584BFF)
#define GIFT_DROP_ADMIN_LEVEL         (11)
#define GIFT_DROP_USE_DISTANCE        (2.2)
#define GIFT_DROP_NEAR_INTERVAL_MS    (200)

enum E_GIFT_DROP_POINT
{
    Float:GiftDropX,
    Float:GiftDropY,
    Float:GiftDropZ,
    Float:GiftDropAngle
}

new const g_GiftDropPoint[][E_GIFT_DROP_POINT] =
{
    {2218.536621, -1942.327514, 18.852500, 176.281494},
    {2225.563232, -1945.914916, 18.852500, 241.158996},
    {2233.257812, -1951.783447, 18.852500, 237.970428},
    {2228.606689, -1960.485229, 18.852500, 153.540084},
    {2222.513427, -1967.561035, 18.852500, 152.516189},
    {2215.021240, -1965.389404, 18.852500, 71.960678},
    {2208.884765, -1958.996337, 18.852500, 49.154594},
    {2203.993896, -1965.528930, 18.852500, 145.027984},
    {2185.063964, -1953.561645, 18.852500, 75.392875},
    {2180.214599, -1963.178710, 18.852500, 151.742736},
    {2183.032226, -1974.115966, 18.852500, 232.482696},
    {2196.281250, -1979.936157, 18.852500, 279.824218},
    {2209.055908, -1976.859130, 18.852500, 335.588928}
};

new const g_GiftDropModels[] = {19056, 19056, 19056};
new g_GiftDropObject[GIFT_DROP_COUNT];
new Text3D:g_GiftDropLabel[GIFT_DROP_COUNT];
new bool:g_GiftDropAvailable[GIFT_DROP_COUNT];
new g_GiftDropOpened[MAX_PLAYERS];
new g_GiftDropNearIndex[MAX_PLAYERS];

new bool:g_GiftDropActive = false;
new g_GiftDropTimeTimer;
new g_GiftDropEndTimer;
new g_GiftDropNearTimer;
new g_GiftDropSerial;

// GUI кнопка
new PlayerText:g_GiftDropBtn[MAX_PLAYERS];
new PlayerText:g_GiftDropBtnText[MAX_PLAYERS];
new bool:g_GiftDropBtnCreated[MAX_PLAYERS];
new bool:g_GiftDropBtnShown[MAX_PLAYERS];

// forward
forward GiftDrop_TimeCheck();
forward GiftDrop_EndEvent();
forward GiftDrop_UpdateNearby();
forward GiftDrop_Respawn(index, serial);
forward GiftDrop_GiveReward(playerid);

// ------------------------------------------------------------------
// Подсчёт личных авто через SQL
// ------------------------------------------------------------------
stock GiftDrop_CountPlayerCars(playerid)
{
    if(playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    new account_id = GetPlayerAccountID(playerid);
    if(account_id <= 0) return 0;

    new query[128];
    new Cache:result;
    new count = 0;

    mysql_format(mysql, query, sizeof query,
        "SELECT COUNT(*) AS cnt FROM ownable_cars WHERE owner_id=%d", account_id);
    result = mysql_query(mysql, query, true);
    if(!mysql_errno() && cache_num_rows(result) > 0)
        count = cache_get_field_content_int(0, "cnt");
    cache_delete(result);

    return count;
}

// ------------------------------------------------------------------
// Взвешенный выбор
// ------------------------------------------------------------------
stock GiftDrop_WeightedPick(const weights[], count)
{
    new total = 0;
    for(new i; i < count; i++) total += weights[i];
    if(total <= 0) return 0;

    new roll = random(total);
    new acc = 0;
    for(new i; i < count; i++)
    {
        acc += weights[i];
        if(roll < acc) return i;
    }
    return count - 1;
}

// ------------------------------------------------------------------
// Управление точками подарков
// ------------------------------------------------------------------
stock GiftDrop_DestroyPoint(index)
{
    if(IsValidDynamicObject(g_GiftDropObject[index]))
        DestroyDynamicObject(g_GiftDropObject[index]);
    if(IsValidDynamic3DTextLabel(g_GiftDropLabel[index]))
        DestroyDynamic3DTextLabel(g_GiftDropLabel[index]);
    g_GiftDropObject[index] = INVALID_STREAMER_ID;
    g_GiftDropLabel[index] = Text3D:INVALID_STREAMER_ID;
    g_GiftDropAvailable[index] = false;
    return 1;
}

stock GiftDrop_CreatePoint(index)
{
    new kind = index % sizeof g_GiftDropModels;
    new color = kind == 1 ? 0xE64BCEFF : 0xF2C94CFF;
    new label[128];

    if(kind == 1)
        format(label, sizeof label, "{E64BCE}Радужный подарок\n{FFFFFF}Нажмите кнопку взаимодействия");
    else
        format(label, sizeof label, "{F2C94C}Обычный подарок\n{FFFFFF}Нажмите кнопку взаимодействия");

    g_GiftDropObject[index] = CreateDynamicObject(g_GiftDropModels[kind],
        g_GiftDropPoint[index][GiftDropX],
        g_GiftDropPoint[index][GiftDropY],
        g_GiftDropPoint[index][GiftDropZ],
        0.0, 0.0, g_GiftDropPoint[index][GiftDropAngle], 0, 0);

    if(!IsValidDynamicObject(g_GiftDropObject[index])) return 0;

    g_GiftDropLabel[index] = CreateDynamic3DTextLabel(label, color,
        g_GiftDropPoint[index][GiftDropX],
        g_GiftDropPoint[index][GiftDropY],
        g_GiftDropPoint[index][GiftDropZ] + 0.9,
        20.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);

    g_GiftDropAvailable[index] = true;
    return 1;
}

// ------------------------------------------------------------------
// TD-кнопка взаимодействия
// ------------------------------------------------------------------
stock GiftDrop_CreateButton(playerid)
{
    if(g_GiftDropBtnCreated[playerid]) return 1;

    g_GiftDropBtn[playerid] = CreatePlayerTextDraw(playerid, 250.0, 345.0, "_");
    PlayerTextDrawLetterSize(playerid, g_GiftDropBtn[playerid], 0.0, 7.5);
    PlayerTextDrawTextSize(playerid, g_GiftDropBtn[playerid], 140.0, 0.0);
    PlayerTextDrawAlignment(playerid, g_GiftDropBtn[playerid], 1);
    PlayerTextDrawColor(playerid, g_GiftDropBtn[playerid], -1);
    PlayerTextDrawUseBox(playerid, g_GiftDropBtn[playerid], 1);
    PlayerTextDrawBoxColor(playerid, g_GiftDropBtn[playerid], 0xE0584BEE);
    PlayerTextDrawBackgroundColor(playerid, g_GiftDropBtn[playerid], 0x000000AA);
    PlayerTextDrawFont(playerid, g_GiftDropBtn[playerid], 0);
    PlayerTextDrawSetProportional(playerid, g_GiftDropBtn[playerid], 0);
    PlayerTextDrawSetSelectable(playerid, g_GiftDropBtn[playerid], true);

    g_GiftDropBtnText[playerid] = CreatePlayerTextDraw(playerid, 320.0, 363.0, "ОТКРЫТЬ ПОДАРОК");
    PlayerTextDrawLetterSize(playerid, g_GiftDropBtnText[playerid], 0.28, 1.3);
    PlayerTextDrawTextSize(playerid, g_GiftDropBtnText[playerid], 130.0, 25.0);
    PlayerTextDrawAlignment(playerid, g_GiftDropBtnText[playerid], 2);
    PlayerTextDrawColor(playerid, g_GiftDropBtnText[playerid], 0xFFFFFFFF);
    PlayerTextDrawSetShadow(playerid, g_GiftDropBtnText[playerid], 0);
    PlayerTextDrawSetOutline(playerid, g_GiftDropBtnText[playerid], 1);
    PlayerTextDrawBackgroundColor(playerid, g_GiftDropBtnText[playerid], 255);
    PlayerTextDrawFont(playerid, g_GiftDropBtnText[playerid], 1);
    PlayerTextDrawSetProportional(playerid, g_GiftDropBtnText[playerid], 1);
    PlayerTextDrawSetSelectable(playerid, g_GiftDropBtnText[playerid], true);

    g_GiftDropBtnCreated[playerid] = true;
    return 1;
}

stock GiftDrop_ShowButton(playerid)
{
    if(g_GiftDropBtnShown[playerid]) return 1;

    GiftDrop_CreateButton(playerid);
    PlayerTextDrawShow(playerid, g_GiftDropBtn[playerid]);
    PlayerTextDrawShow(playerid, g_GiftDropBtnText[playerid]);
    SelectTextDraw(playerid, 0xFFFFFFAA);

    g_GiftDropBtnShown[playerid] = true;
    return 1;
}

stock GiftDrop_HideButton(playerid)
{
    if(!g_GiftDropBtnShown[playerid]) return 1;

    if(g_GiftDropBtnCreated[playerid])
    {
        PlayerTextDrawHide(playerid, g_GiftDropBtn[playerid]);
        PlayerTextDrawHide(playerid, g_GiftDropBtnText[playerid]);
    }

    CancelSelectTextDraw(playerid);
    g_GiftDropBtnShown[playerid] = false;
    return 1;
}

// ------------------------------------------------------------------
// Жизненный цикл
// ------------------------------------------------------------------
stock GiftDrop_Init()
{
    for(new i; i < GIFT_DROP_COUNT; i++)
    {
        g_GiftDropObject[i] = INVALID_STREAMER_ID;
        g_GiftDropLabel[i] = Text3D:INVALID_STREAMER_ID;
        g_GiftDropAvailable[i] = false;
    }
    for(new playerid; playerid < MAX_PLAYERS; playerid++)
    {
        g_GiftDropOpened[playerid] = 0;
        g_GiftDropNearIndex[playerid] = -1;
    }

    g_GiftDropActive = false;
    g_GiftDropSerial = 0;

    g_GiftDropTimeTimer = SetTimer("GiftDrop_TimeCheck", 10000, true);
    return 1;
}

stock GiftDrop_Shutdown()
{
    GiftDrop_EndEvent();

    if(g_GiftDropTimeTimer) { KillTimer(g_GiftDropTimeTimer); g_GiftDropTimeTimer = 0; }
    if(g_GiftDropEndTimer) { KillTimer(g_GiftDropEndTimer); g_GiftDropEndTimer = 0; }
    if(g_GiftDropNearTimer) { KillTimer(g_GiftDropNearTimer); g_GiftDropNearTimer = 0; }
    return 1;
}

stock GiftDrop_Start()
{
    if(g_GiftDropActive) return 0;
    
    g_GiftDropActive = true;
    g_GiftDropSerial++;

    // Сброс лимитов на новую волну
    for(new playerid; playerid < MAX_PLAYERS; playerid++)
        g_GiftDropOpened[playerid] = 0;

    // Создать все точки
    for(new i; i < GIFT_DROP_COUNT; i++)
    {
        if(!GiftDrop_CreatePoint(i))
        {
            GiftDrop_EndEvent();
            print("[GiftDrop] Не удалось создать все подарки.");
            return 0;
        }
    }

    g_GiftDropNearTimer = SetTimer("GiftDrop_UpdateNearby", GIFT_DROP_NEAR_INTERVAL_MS, true);

    if(g_GiftDropEndTimer) KillTimer(g_GiftDropEndTimer);
    g_GiftDropEndTimer = SetTimer("GiftDrop_EndEvent", GIFT_DROP_DURATION_MS, false);

    SendClientMessageToAll(GIFT_DROP_COLOR, "[ДРОП] Подарки появились! У вас есть 15 минут, чтобы их собрать.");

    foreach(new playerid : Player)
    {
        if(IsPlayerConnected(playerid))
            Streamer_Update(playerid);
    }
    return 1;
}

public GiftDrop_EndEvent()
{
    if(!g_GiftDropActive) return 1;

    g_GiftDropActive = false;
    g_GiftDropSerial++;

    if(g_GiftDropEndTimer) { KillTimer(g_GiftDropEndTimer); g_GiftDropEndTimer = 0; }
    if(g_GiftDropNearTimer) { KillTimer(g_GiftDropNearTimer); g_GiftDropNearTimer = 0; }

    for(new i; i < GIFT_DROP_COUNT; i++)
        GiftDrop_DestroyPoint(i);

    for(new playerid; playerid < MAX_PLAYERS; playerid++)
    {
        g_GiftDropNearIndex[playerid] = -1;
        g_GiftDropOpened[playerid] = 0;   // сброс лимита по окончании
        GiftDrop_HideButton(playerid);
    }

    SendClientMessageToAll(GIFT_DROP_COLOR, "[ДРОП] Событие завершено. Спасибо за участие!");
    return 1;
}

// ------------------------------------------------------------------
// Тайминг: каждый час 05:00–23:00, длительность 15 минут
// ------------------------------------------------------------------
public GiftDrop_TimeCheck()
{
    new hour, minute, second;
    gettime(hour, minute, second);

    if(hour >= 5 && hour <= 23)
    {
        if(minute == 0 && !g_GiftDropActive)
        {
            GiftDrop_Start();
        }
        else if(minute > 0 && minute < 15 && !g_GiftDropActive)
        {
            GiftDrop_Start();
            if(g_GiftDropEndTimer) KillTimer(g_GiftDropEndTimer);
            new remaining_ms = GIFT_DROP_DURATION_MS - (minute * 60 * 1000 + second * 1000);
            g_GiftDropEndTimer = SetTimer("GiftDrop_EndEvent", remaining_ms, false);
        }
    }
    else
    {
        if(g_GiftDropActive)
            GiftDrop_EndEvent();
    }
    return 1;
}

// ------------------------------------------------------------------
// Взаимодействие
// ------------------------------------------------------------------
stock GiftDrop_Nearest(playerid)
{
    if(!g_GiftDropActive ||
       GetPlayerState(playerid) != PLAYER_STATE_ONFOOT ||
       GetPlayerVirtualWorld(playerid) != 0 ||
       GetPlayerInterior(playerid) != 0)
        return -1;

    new nearest = -1;
    new Float:nearestDistance = GIFT_DROP_USE_DISTANCE;

    for(new i; i < GIFT_DROP_COUNT; i++)
    {
        if(!g_GiftDropAvailable[i]) continue;

        new Float:distance = GetPlayerDistanceFromPoint(playerid,
            g_GiftDropPoint[i][GiftDropX],
            g_GiftDropPoint[i][GiftDropY],
            g_GiftDropPoint[i][GiftDropZ]);

        if(distance < nearestDistance)
        {
            nearestDistance = distance;
            nearest = i;
        }
    }
    return nearest;
}

stock GiftDrop_TryCollect(playerid, index = -1)
{
    if(!g_GiftDropActive) return 0;

    if(index == -1) index = GiftDrop_Nearest(playerid);
    if(index == -1 || index < 0 || index >= GIFT_DROP_COUNT) return 0;
    if(!g_GiftDropAvailable[index]) return 0;

    // Лимит 5 подарков на игрока за волну
    if(g_GiftDropOpened[playerid] >= GIFT_DROP_LIMIT)
    {
        SendClientMessage(playerid, GIFT_DROP_COLOR, "[ДРОП] Вы уже собрали 5 подарков на этом событии.");
        GiftDrop_HideButton(playerid);
        return 1;
    }

    // Кулдаун 3 секунды на игрока
    if(GetPVarInt(playerid, "gift_drop_cd") > gettime()) return 0;
    SetPVarInt(playerid, "gift_drop_cd", gettime() + GIFT_DROP_PLAYER_CD);

    // Уничтожаем подарок
    GiftDrop_DestroyPoint(index);
    g_GiftDropOpened[playerid]++;
    g_GiftDropNearIndex[playerid] = -1;
    GiftDrop_HideButton(playerid);

    // Награда и возрождение
    SetTimerEx("GiftDrop_GiveReward", 150, false, "i", playerid);
    SetTimerEx("GiftDrop_Respawn", GIFT_DROP_RESPAWN_MS, false, "ii", index, g_GiftDropSerial);

    // Сообщение
    if(g_GiftDropOpened[playerid] >= GIFT_DROP_LIMIT)
        SendClientMessage(playerid, GIFT_DROP_COLOR, "[ДРОП] Лимит подарков (5) на этом событии достигнут.");
    else
    {
        new msg[96];
        format(msg, sizeof msg, "[ДРОП] Открыто подарков: %d/%d.", g_GiftDropOpened[playerid], GIFT_DROP_LIMIT);
        SendClientMessage(playerid, GIFT_DROP_COLOR, msg);
    }
    return 1;
}

public GiftDrop_UpdateNearby()
{
    if(!g_GiftDropActive) return 1;

    for(new playerid; playerid < MAX_PLAYERS; playerid++)
    {
        if(!IsPlayerConnected(playerid)) continue;

        new index = GiftDrop_Nearest(playerid);
        g_GiftDropNearIndex[playerid] = index;

        // Нет подарка рядом или лимит исчерпан — прячем кнопку
        if(index == -1 || g_GiftDropOpened[playerid] >= GIFT_DROP_LIMIT)
        {
            GiftDrop_HideButton(playerid);
            continue;
        }

        // АВТО-ПОДБОР: как только игрок вошёл в зону подарка — пытаемся собрать.
        // TryCollect сам проверит кулдаун и лимит.
        if(!GiftDrop_TryCollect(playerid, index))
        {
            // Не собралось (кулдаун ещё идёт) — показываем кнопку для ручного клика.
            GiftDrop_ShowButton(playerid);
        }
    }
    return 1;
}

public GiftDrop_Respawn(index, serial)
{
    if(!g_GiftDropActive || serial != g_GiftDropSerial) return 0;
    if(index < 0 || index >= GIFT_DROP_COUNT) return 0;
    if(!g_GiftDropAvailable[index])
        GiftDrop_CreatePoint(index);
    return 1;
}

// ------------------------------------------------------------------
// Выдача награды
// ------------------------------------------------------------------
public GiftDrop_GiveReward(playerid)
{
    if(!IsPlayerConnected(playerid) || !IsPlayerLogged(playerid)) return 0;

    new const money_amounts[]  = {100000, 500000, 800000, 1000000};
    new const money_weights[]  = {80, 50, 38, 15};

    new const donate_amounts[] = {30, 60, 100, 500};
    new const donate_weights[] = {80, 50, 38, 15};

    new const skin_ids[]       = {24, 175, 89, 285};
    new const skin_weights[]   = {80, 50, 38, 2};

    new const car_models[]     = {28722, 28702, 28719, 28744};
    new const car_weights[]    = {80, 50, 25, 2};

    new roll = random(185);
    new msg[160];

    if(roll < 70) // 38% — Деньги
        {
        new idx = GiftDrop_WeightedPick(money_weights, 4);
        new money = money_amounts[idx];
        AddPlayerData(playerid, P_BANK, +, money);
        UpdatePlayerDatabaseInt(playerid, "bank", GetPlayerBankMoney(playerid));
        BankLog(playerid, money, "Подарок: Деньги");

        format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Вы получили {66CC00}%d рублей{FFFFFF} на банковский баланс!", money);
        SendClientMessage(playerid, 0xFFFFFFFF, msg);
    }
    else if(roll < 125) // 30% — Донат
    {
        new idx = GiftDrop_WeightedPick(donate_weights, 4);
        new donate = donate_amounts[idx];
        GivePlayerDonateRub(playerid, donate, "Подарок: Донат", true, true);

        format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Вы получили {FF00FF}%d BC{FFFFFF} на баланс!", donate);
        SendClientMessage(playerid, 0xFFFFFFFF, msg);
    }
    else if(roll < 165) // 22% — Скин
    {
        new idx = GiftDrop_WeightedPick(skin_weights, 4);
        new skin = skin_ids[idx];
        if(GivePlayerOwnableSkinEx(playerid, skin))
        {
            format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Вы получили скин ID {FFAA00}%d{FFFFFF}! Он добавлен в инвентарь (одежда).", skin);
        }
        else
        {
            AddPlayerData(playerid, P_BANK, +, 1000000);
            UpdatePlayerDatabaseInt(playerid, "bank", GetPlayerBankMoney(playerid));
            BankLog(playerid, 1000000, "Подарок: компенсация за скин");

            format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Инвентарь полон. Начислена компенсация: {66CC00}1.000.000 рублей");
        }
        SendClientMessage(playerid, 0xFFFFFFFF, msg);
    }
    else // 11% — Авто
    {
        new cars_now = GiftDrop_CountPlayerCars(playerid);
        new slots = GetPlayerCarSlots(playerid);

        if(cars_now >= slots)
        {
            AddPlayerData(playerid, P_BANK, +, 5000000);
            UpdatePlayerDatabaseInt(playerid, "bank", GetPlayerBankMoney(playerid));
            BankLog(playerid, 5000000, "Подарок: компенсация за авто");

            format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Нет свободного слота под авто. Компенсация: {66CC00}5.000.000 рублей");
        }
        else
        {
            new idx = GiftDrop_WeightedPick(car_weights, 4);
            new model = car_models[idx];
            GivePlayerCar(playerid, model, 0, 0);

            format(msg, sizeof msg, "{FFD700}[ПОДАРОК] {FFFFFF}Вы получили авто (ID: {FFAA00}%d{FFFFFF})! Проверьте {66CC00}/car", model);
        }
        SendClientMessage(playerid, 0xFFFFFFFF, msg);
    }

    SendClientMessageToAll(GIFT_DROP_COLOR, "{FFD700}[ПОДАРКИ] {FFFFFF}Один из подарков был открыт!");
    return 1;
}

// ------------------------------------------------------------------
// Хендлеры для внешних вызовов (из lonexs.pwn)
// ------------------------------------------------------------------
stock GiftDrop_OnClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
    if(!g_GiftDropBtnCreated[playerid] || !g_GiftDropBtnShown[playerid]) return 0;

    if(playertextid == g_GiftDropBtn[playerid] || playertextid == g_GiftDropBtnText[playerid])
    {
        GiftDrop_TryCollect(playerid);
        return 1;
    }
    return 0;
}

stock GiftDrop_OnKeyStateChange(playerid, newkeys)
{
    if(!g_GiftDropActive || g_GiftDropNearIndex[playerid] == -1) return 0;

    if(newkeys & KEY_YES || newkeys & KEY_ACTION || newkeys & KEY_CTRL_BACK)
    {
        GiftDrop_TryCollect(playerid, g_GiftDropNearIndex[playerid]);
        return 1;
    }
    return 0;
}

stock GiftDrop_ResetPlayer(playerid)
{
    g_GiftDropOpened[playerid] = 0;
    g_GiftDropNearIndex[playerid] = -1;
    g_GiftDropBtnCreated[playerid] = false;
    g_GiftDropBtnShown[playerid] = false;
    return 1;
}

stock GiftDrop_OnPlayerDisconnect(playerid)
{
    g_GiftDropNearIndex[playerid] = -1;
    GiftDrop_HideButton(playerid);
    return 1;
}

// ------------------------------------------------------------------
// Админ-команды
// ------------------------------------------------------------------
CMD:startdrop(playerid, params[])
{
    #pragma unused params
    if(!IsPlayerLogged(playerid) || GetPlayerAdminEx(playerid) < GIFT_DROP_ADMIN_LEVEL)
        return SendClientMessage(playerid, 0xFF6600FF, "Недостаточно прав.");

    if(g_GiftDropActive)
        return SendClientMessage(playerid, GIFT_DROP_COLOR, "[ДРОП] Событие уже запущено.");

    SendClientMessage(playerid, 0x66CC00FF, "[ДРОП] Вы вручную запустили волну подарков на 15 минут!");

    SetPlayerPos(playerid, g_GiftDropPoint[0][GiftDropX], g_GiftDropPoint[0][GiftDropY], g_GiftDropPoint[0][GiftDropZ] + 1.0);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);

    GiftDrop_Start();

    Streamer_Update(playerid);
    return 1;
}

CMD:stopdrop(playerid, params[])
{
    #pragma unused params
    if(!IsPlayerLogged(playerid) || GetPlayerAdminEx(playerid) < GIFT_DROP_ADMIN_LEVEL)
        return SendClientMessage(playerid, 0xFF6600FF, "Недостаточно прав.");

    GiftDrop_EndEvent();
    return 1;
}