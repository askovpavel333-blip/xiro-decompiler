#include "../include/added/antidm.inc"
#include "../include/added/house_robbery.inc"

// кто получает строку Anti-DM
public AntiDM_IsAdmin(playerid)
{
    return IsPlayerLogged(playerid) && GetPlayerAdminEx(playerid) > 0;
}

// 1 = бой с причиной, строки не будет
public AntiDM_HasReason(attackerid, victimid)
{
    if(!IsPlayerLogged(attackerid) || !IsPlayerLogged(victimid)) return 1;
    // задержание
    if(IsPlayerInPoliceTeam(attackerid) && GetPlayerSuspect(victimid) > 0) return 1;
    if(IsPlayerInPoliceTeam(victimid) && GetPlayerSuspect(attackerid) > 0) return 1;
    // идёт захват территории: бой между двумя командами капта
    if(g_capture[C_STATUS])
    {
        new a = GetPlayerTeamEx(attackerid), v = GetPlayerTeamEx(victimid);
        if((a == g_capture[C_ATTACK_TEAM] && v == g_capture[C_PROTECT_TEAM])
            || (a == g_capture[C_PROTECT_TEAM] && v == g_capture[C_ATTACK_TEAM])) return 1;
    }
    return 0;
}

