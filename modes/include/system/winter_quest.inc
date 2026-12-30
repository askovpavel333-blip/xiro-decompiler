// Winter quest removed. Empty functions for the calls left in the gamemode.
stock WQ_AdminSetStage(playerid,const params[])
{
    #pragma unused playerid, params
    return 0;
}
stock WQ_AdminTeleport(playerid,const params[])
{
    #pragma unused playerid, params
    return 0;
}
stock WQ_AdminTest(playerid,const params[])
{
    #pragma unused playerid, params
    return 0;
}
stock WQ_HandlePacket(playerid,JSON:json)
{
    #pragma unused playerid, json
    return 0;
}
stock WQ_HardTeleportRefresh(playerid)
{
    #pragma unused playerid
    return 0;
}
stock WQ_OnSpawn(playerid)
{
    #pragma unused playerid
    return 0;
}
stock WQ_RefreshInteraction(playerid)
{
    #pragma unused playerid
    return 0;
}
stock WQ_RequestExit(playerid)
{
    #pragma unused playerid
    return 0;
}
stock WQ_TryInteract(playerid)
{
    #pragma unused playerid
    return 0;
}
stock WQ_VisualChanged(playerid)
{
    #pragma unused playerid
    return 0;
}
stock bool:WQ_Automated(playerid)
{
    #pragma unused playerid
    return false;
}
stock bool:WQ_ChatBlocked(playerid)
{
    #pragma unused playerid
    return false;
}
stock bool:WQ_IsInstance(playerid)
{
    #pragma unused playerid
    return false;
}
stock bool:WQ_Silent(playerid)
{
    #pragma unused playerid
    return false;
}
stock WQ_HidePrompt(playerid, bool:send = true)
{
    #pragma unused playerid, send
    return 0;
}
stock WQ_ResetPlayer(playerid, bool:send = true)
{
    #pragma unused playerid, send
    return 0;
}
stock WQ_ResetRuntime(playerid, bool:send = true)
{
    #pragma unused playerid, send
    return 0;
}
stock WQ_HudClose(playerid, bool:send = true)
{
    #pragma unused playerid, send
    return 0;
}
stock WQ_HudShow(playerid, const text[] = "")
{
    #pragma unused playerid, text
    return 0;
}
stock bool:WQ_HudAllowed(playerid)
{
    #pragma unused playerid
    return true;
}
stock WQ_HudPacket(playerid,JSON:json)
{
    #pragma unused playerid, json
    return 0;
}
stock WQ_ToggleHud(playerid,const params[])
{
    #pragma unused playerid, params
    return 0;
}
stock WQ_DialogResponse(playerid,dialogid,response,listitem)
{
    #pragma unused playerid, dialogid, response, listitem
    return 0;
}
stock WQ_Init() return 1;
stock bool:WQ_IsAnyQuestTruck(vehicleid)
{
    #pragma unused vehicleid
    return false;
}
stock bool:WQ_IsQuestTruck(playerid,vehicleid)
{
    #pragma unused playerid, vehicleid
    return false;
}
stock bool:WQ_OnVehicleDeath(vehicleid)
{
    #pragma unused vehicleid
    return false;
}
stock bool:WQ_MergeInteraction(playerid,bool:toggle,bool:winterSource)
{
    #pragma unused playerid, winterSource
    return toggle;
}
stock WQ_NotifyClick(playerid, type, id, subid)
{
    #pragma unused playerid, type, id, subid
    return 0;
}
stock WQ_OnEnterArea(playerid,areaid)
{
    #pragma unused playerid, areaid
    return 0;
}
stock WQ_OnLeaveArea(playerid,areaid)
{
    #pragma unused playerid, areaid
    return 0;
}
stock WQ_TeleportWorld(playerid,interior,world)
{
    #pragma unused playerid, interior
    return world;
}
