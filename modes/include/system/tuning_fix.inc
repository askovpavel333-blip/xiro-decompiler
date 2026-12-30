// ===== Применение купленного тюнинга личного авто (источник - данные машины из базы) =====
stock Tuning_Index(vehicleid)
{
    if(vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !IsValidVehicle(vehicleid) || !IsAOwnableCar(vehicleid)) return -1;
    new index = GetVehicleData(vehicleid, V_ACTION_ID);
    if(index < 0 || index >= MAX_OWNABLE_CARS) return -1;
    return index;
}

stock Tuning_StrobType(vehicleid)
{
    new index = Tuning_Index(vehicleid);
    if(index == -1) return vInfo[vehicleid][vStrob];
    return GetOwnableCarData(index, OC_STROBOSCOPE);
}

stock Tuning_Queue(vehicleid, delay = 500)
{
    new index = Tuning_Index(vehicleid);
    if(index == -1) return 0;
    SetTimerEx("Tuning_Apply", delay, false, "ii", vehicleid, GetOwnableCarData(index, OC_SQL_ID));
    return 1;
}

forward Tuning_Apply(vehicleid, sqlid);
public Tuning_Apply(vehicleid, sqlid)
{
    new index = Tuning_Index(vehicleid);
    if(index == -1 || GetOwnableCarData(index, OC_SQL_ID) != sqlid) return 0;

    vInfo[index][body_colors] = GetOwnableCarData(index, OC_body_colors);
    vInfo[index][wheel_colors] = GetOwnableCarData(index, OC_wheelcolors);
    vInfo[index][tonir_ft] = GetOwnableCarData(index, OC_tonir_ft);
    vInfo[index][tonir_rr] = GetOwnableCarData(index, OC_tonir_rr);
    vInfo[index][lights_color] = GetOwnableCarData(index, OC_lights_color);
    vInfo[index][underlights_color] = GetOwnableCarData(index, OC_underlights_color);
    vInfo[index][underlights_color_lf] = GetOwnableCarData(index, OC_underlights_color_lf);
    vInfo[index][underlights_color_rt] = GetOwnableCarData(index, OC_underlights_color_rt);
    vInfo[index][vEnableNeon] = GetOwnableCarData(index, OC_EnableNeon);

    new strobe = GetOwnableCarData(index, OC_STROBOSCOPE), horn = GetOwnableCarData(index, OC_HORN);
    new nitrolvl = GetOwnableCarData(index, OC_NITRO), lc = GetOwnableCarData(index, OC_LAUCH), fstate = GetOwnableCarData(index, OC_FSTATE);
    vInfo[index][vStrob] = strobe;       vInfo[vehicleid][vStrob] = strobe;
    vInfo[index][vHornSound] = horn;     vInfo[vehicleid][vHornSound] = horn;
    vInfo[index][vNitro] = nitrolvl;     vInfo[vehicleid][vNitro] = nitrolvl;
    vInfo[index][vLaunchControl] = lc;   vInfo[vehicleid][vLaunchControl] = lc;
    vInfo[index][vFstate] = fstate;      vInfo[vehicleid][vFstate] = fstate;

    ApplyOwnableVehicleColors(vehicleid, index);
    TechCenter_ApplyPerformance(vehicleid);

    foreach(new p : Player)
    {
        new bool:inside = (GetPlayerVehicleID(p) == vehicleid);
        if(!inside && !IsVehicleStreamedIn(vehicleid, p)) continue;
        SendVehicleNitroType(p, vehicleid, nitrolvl);
        SetVehicleHornSoundForPlayer(p, vehicleid, horn);
        if(strobe > 0 && EnableStrob[vehicleid]) SetVehicleStroboscopeForPlayer(p, vehicleid, strobe - 1);
        if(!inside || GetPlayerState(p) != PLAYER_STATE_DRIVER) continue;
        if(fstate == FSTATE_COMFORT || fstate == FSTATE_SPORT || fstate == FSTATE_SPORT_PLUS) SendCarFirmware(p, fstate);
        launch[p] = (lc != 0);
        if(lc) SetVehicleLaunchControlFP(p, vehicleid, lc);
    }
    return 1;
}

stock Tuning_FirmwareProgress(playerid, index, line)
{
    new parts;
    switch(line)
    {
        case FSTATE_COMFORT: parts = !!GetOwnableCarData(index, OC_COMFORT_PL) + !!GetOwnableCarData(index, OC_COMFORT1) + !!GetOwnableCarData(index, OC_COMFORT2) + !!GetOwnableCarData(index, OC_COMFORT3) + !!GetOwnableCarData(index, OC_COMFORT4);
        case FSTATE_SPORT: parts = !!GetOwnableCarData(index, OC_SPORT) + !!GetOwnableCarData(index, OC_SPORT1) + !!GetOwnableCarData(index, OC_SPORT2) + !!GetOwnableCarData(index, OC_SPORT3) + !!GetOwnableCarData(index, OC_SPORT4);
        case FSTATE_DRIFT: parts = !!GetOwnableCarData(index, OC_DRIFT) + !!GetOwnableCarData(index, OC_DRIFT1) + !!GetOwnableCarData(index, OC_DRIFT2) + !!GetOwnableCarData(index, OC_DRIFT3) + !!GetOwnableCarData(index, OC_DRIFT4);
        case FSTATE_SPORT_PLUS: parts = !!GetOwnableCarData(index, OC_SPORT_PL) + !!GetOwnableCarData(index, OC_SPORT_PL1) + !!GetOwnableCarData(index, OC_SPORT_PL2) + !!GetOwnableCarData(index, OC_SPORT_PL3) + !!GetOwnableCarData(index, OC_SPORT_PL4);
    }
    new msg[128];
    format(msg, sizeof msg, "{FFCC00}| {FFFFFF}Куплено деталей прошивки: %d из 5. Она установится, когда купите все 5.", parts);
    return SendClientMessage(playerid, -1, msg);
}
