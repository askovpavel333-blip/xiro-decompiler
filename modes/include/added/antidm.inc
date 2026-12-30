/*
    ANTI-DM как на BLACK RUSSIA — LAIRD (приватка: @lairds_bot)

    Никого не наказывает. Когда игрок бьёт или стреляет в другого без причины,
    админам в чат приходит фиолетовая строка:
        [ANTI-DM]: Игрок Nick_Name[12] атакует игрока Other_Name[34] без причины.

    Строки НЕ будет, если:
      - жертва сама била атакующего за последние 60 секунд (ответ на атаку);
      - ваш мод сказал, что причина есть (зелёная зона, капт, дуэль, мероприятие,
        полицейский и разыскиваемый и т.д.) — см. AntiDM_HasReason ниже.
    По одной паре «атакующий — жертва» строка приходит не чаще раза в 30 секунд.
    Пропущенные удары пишутся в server_log (по ним видно, почему строки не было).

    ПОДКЛЮЧЕНИЕ (2 строки):

    1) В мод, после #include <a_samp>:
           #include "antidm.pwn"
       (файл положить рядом с модом или в pawno/include)

    2) В OnPlayerTakeDamage, ПОСЛЕ всех ваших проверок, которые отменяют урон
       (зелёная зона, бессмертие, ранение и т.п.):
           if(issuerid != INVALID_PLAYER_ID) AntiDM_OnHit(issuerid, playerid);
       Если урон у вас считается в OnPlayerGiveDamage — вызывайте там:
           AntiDM_OnHit(playerid, damagedid);

    НАСТРОЙКА ПОД ВАШ МОД (по желанию, где угодно в моде):

    - Кто получает строку. Без этого — только залогиненные в RCON.
          public AntiDM_IsAdmin(playerid)
          {
              return PlayerInfo[playerid][pAdmin] > 0;   // ваша переменная админки
          }

    - Когда бой «с причиной» (строки не будет). Верните 1 — причина есть.
          public AntiDM_HasReason(attackerid, victimid)
          {
              if(!IsLogged(attackerid) || !IsLogged(victimid)) return 1;      // ещё не вошли
              if(InGreenZone(attackerid) || InGreenZone(victimid)) return 1;   // зелёная зона
              if(InCapture(attackerid) || InCapture(victimid)) return 1;       // капт
              if(IsCop(attackerid) && GetWanted(victimid) > 0) return 1;      // задержание
              if(IsCop(victimid) && GetWanted(attackerid) > 0) return 1;
              return 0;
          }
      Имена функций в примере условные — подставьте свои из мода.
      Объявлять forward не нужно, include делает это сам.

    Настройки ниже можно переопределить #define до #include.
*/

#if defined _laird_antidm_included
    #endinput
#endif
#define _laird_antidm_included

#if !defined ANTIDM_RESPONSE
    #define ANTIDM_RESPONSE     (60)            // сколько секунд удар жертвы считается «ответом на атаку»
#endif
#if !defined ANTIDM_REPEAT
    #define ANTIDM_REPEAT       (30)            // не чаще раза в N секунд по одной паре
#endif
#if !defined ANTIDM_SLOTS
    #define ANTIDM_SLOTS        (8)             // сколько последних противников помнить на игрока
#endif
#if !defined ANTIDM_COLOR
    #define ANTIDM_COLOR        (0x9842E5FF)    // цвет строки, как на BR
#endif
#if !defined ANTIDM_LOG_SKIPS
    #define ANTIDM_LOG_SKIPS    (1)             // 0 — не писать пропущенные удары в server_log
#endif

forward AntiDM_IsAdmin(playerid);
forward AntiDM_HasReason(attackerid, victimid);

// Игрок хранится по хешу ника, а не по id: после перезахода чужой id ничего не наследует,
// а свой ник после перезахода сохраняет «ответ на атаку». Хуки входа/выхода не нужны.
static g_ad_owner[MAX_PLAYERS];
static g_ad_hit_key[MAX_PLAYERS][ANTIDM_SLOTS], g_ad_hit_at[MAX_PLAYERS][ANTIDM_SLOTS];
static g_ad_note_key[MAX_PLAYERS][ANTIDM_SLOTS], g_ad_note_at[MAX_PLAYERS][ANTIDM_SLOTS];
static g_ad_skip_key[MAX_PLAYERS][ANTIDM_SLOTS], g_ad_skip_at[MAX_PLAYERS][ANTIDM_SLOTS];
static g_ad_fn_admin = -2, g_ad_fn_reason = -2;

static stock AntiDM_Name(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof name);
    return name;
}

static stock AntiDM_Key(playerid)
{
    new name[MAX_PLAYER_NAME + 1], hash = 5381;
    GetPlayerName(playerid, name, sizeof name);
    for(new i; name[i] != EOS; i++) hash = hash * 33 + name[i];
    return hash ? hash : 1;
}

// Записи прежнего владельца этого id стираются при первом обращении нового.
static stock AntiDM_Own(playerid, key)
{
    if(g_ad_owner[playerid] == key) return 1;
    g_ad_owner[playerid] = key;
    for(new i; i < ANTIDM_SLOTS; i++)
    {
        g_ad_hit_key[playerid][i] = 0;  g_ad_hit_at[playerid][i] = 0;
        g_ad_note_key[playerid][i] = 0; g_ad_note_at[playerid][i] = 0;
        g_ad_skip_key[playerid][i] = 0; g_ad_skip_at[playerid][i] = 0;
    }
    return 1;
}

// Есть ли свежая (не старше window секунд) запись про key.
static stock AntiDM_Find(const keys[], const ats[], key, now, window)
{
    for(new i; i < ANTIDM_SLOTS; i++)
        if(keys[i] == key && ats[i] && now - ats[i] < window) return 1;
    return 0;
}

// Записать key: та же запись обновляется, иначе занимается самая старая.
static stock AntiDM_Put(keys[], ats[], key, now)
{
    new slot = 0;
    for(new i; i < ANTIDM_SLOTS; i++)
    {
        if(keys[i] == key) { slot = i; break; }
        if(ats[i] < ats[slot]) slot = i;
    }
    keys[slot] = key;
    ats[slot] = now;
    return 1;
}

static stock AntiDM_CallAdmin(playerid)
{
    if(g_ad_fn_admin == -2) g_ad_fn_admin = funcidx("AntiDM_IsAdmin");
    if(g_ad_fn_admin == -1) return IsPlayerAdmin(playerid);
    return CallLocalFunction("AntiDM_IsAdmin", "i", playerid);
}

static stock AntiDM_CallReason(attackerid, victimid)
{
    if(g_ad_fn_reason == -2) g_ad_fn_reason = funcidx("AntiDM_HasReason");
    if(g_ad_fn_reason == -1) return 0;
    return CallLocalFunction("AntiDM_HasReason", "ii", attackerid, victimid);
}

static stock AntiDM_SendToAdmins(const text[])
{
    for(new i; i < MAX_PLAYERS; i++)
        if(IsPlayerConnected(i) && !IsPlayerNPC(i) && AntiDM_CallAdmin(i))
            SendClientMessage(i, ANTIDM_COLOR, text);
    return 1;
}

// Урон attackerid по victimid прошёл. Возвращает 1, если админам ушла строка.
stock AntiDM_OnHit(attackerid, victimid)
{
    if(attackerid == victimid || !IsPlayerConnected(attackerid) || !IsPlayerConnected(victimid)) return 0;
    if(IsPlayerNPC(attackerid) || IsPlayerNPC(victimid)) return 0;

    new now = gettime(), attacker_key = AntiDM_Key(attackerid), victim_key = AntiDM_Key(victimid);
    AntiDM_Own(attackerid, attacker_key);
    AntiDM_Own(victimid, victim_key);

    // Ответ на атаку: жертва сама била атакующего недавно. Этот удар записываем уже после проверки.
    new answered = AntiDM_Find(g_ad_hit_key[attackerid], g_ad_hit_at[attackerid], victim_key, now, ANTIDM_RESPONSE);
    AntiDM_Put(g_ad_hit_key[victimid], g_ad_hit_at[victimid], attacker_key, now);

    if(answered || AntiDM_CallReason(attackerid, victimid))
    {
        #if ANTIDM_LOG_SKIPS
        if(!AntiDM_Find(g_ad_skip_key[attackerid], g_ad_skip_at[attackerid], victim_key, now, ANTIDM_REPEAT))
        {
            AntiDM_Put(g_ad_skip_key[attackerid], g_ad_skip_at[attackerid], victim_key, now);
            static const reasons[][] = {"mod", "answer"};
            printf("[ANTI-DM] skip %s[%d] -> %s[%d] reason=%s", AntiDM_Name(attackerid), attackerid,
                AntiDM_Name(victimid), victimid, reasons[answered ? 1 : 0]);
        }
        #endif
        return 0;
    }

    if(AntiDM_Find(g_ad_note_key[attackerid], g_ad_note_at[attackerid], victim_key, now, ANTIDM_REPEAT)) return 0;
    AntiDM_Put(g_ad_note_key[attackerid], g_ad_note_at[attackerid], victim_key, now);

    new text[144];
    format(text, sizeof text, "[ANTI-DM]: Игрок %s[%d] атакует игрока %s[%d] без причины.",
        AntiDM_Name(attackerid), attackerid, AntiDM_Name(victimid), victimid);
    AntiDM_SendToAdmins(text);
    printf("[ANTI-DM] %s[%d] -> %s[%d]", AntiDM_Name(attackerid), attackerid, AntiDM_Name(victimid), victimid);
    return 1;
}
