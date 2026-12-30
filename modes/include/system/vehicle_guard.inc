#if defined _lonexs_vehicle_guard_included
    #endinput
#endif
#define _lonexs_vehicle_guard_included

new bool:g_tc_guarded_vehicle[MAX_VEHICLES];
new g_tc_guard_owner[MAX_VEHICLES];

stock TC_GuardVehicle(vehicleid, bool:guard)
{
	if(vehicleid < 1 || vehicleid >= MAX_VEHICLES) return 0;
	g_tc_guarded_vehicle[vehicleid] = guard;
	if(!guard)
		g_tc_guard_owner[vehicleid] = -1;
	return 1;
}

stock TC_RegisterGuardedVehicle(vehicleid, playerid)
{
	if(vehicleid < 1 || vehicleid >= MAX_VEHICLES) return 0;
	g_tc_guarded_vehicle[vehicleid] = true;
	g_tc_guard_owner[vehicleid] = playerid;
	return 1;
}

stock TC_IsGuardedVehicle(vehicleid)
{
	if(vehicleid < 1 || vehicleid >= MAX_VEHICLES) return 0;
	return g_tc_guarded_vehicle[vehicleid];
}

