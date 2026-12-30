#if defined _frostbattle_included
	#endinput
#endif
#define _frostbattle_included

forward EventDacha_OnFrostBattleStart(playerid);
forward EventDacha_OnFrostBattleResult(playerid, result);

#define MB_MAX_PLAYERS			(16)
#define MB_MIN_PLAYERS			(2)
#define MB_START_DELAY			(15)

#define MB_WORLD				(7)
#define MB_INTERIOR				(1)

#define MB_SKIN_RED				(24)
#define MB_SKIN_BLUE			(88)
#define MB_COLOR_RED			(0xFF3030FF)
#define MB_COLOR_BLUE			(0x3070FFFF)

#define MB_ROUND_TIME			(180)
#define MB_FREEZE_TIME			(10)
#define MB_ROUNDS_TO_WIN		(6)

#define MB_WEAPON_PISTOL		(24)
#define MB_WEAPON_SHOTGUN		(25)
#define MB_WEAPON_AK			(30)
#define MB_WEAPON_AMMO			(1000)

#define MB_FADE_SHOW			(2000)
#define MB_FADE_WAIT			(3000)
#define MB_FADE_HIDE			(3000)

#define MB_T_FADE_MID			(5000)
#define MB_T_FADE_END			(3000)
#define MB_T_ROUND_PAUSE		(4000)

#define MB_ST_IDLE				(0)
#define MB_ST_START				(1)
#define MB_ST_PREP				(2)
#define MB_ST_FREEZE			(3)
#define MB_ST_LIVE				(4)
#define MB_ST_ROUNDEND			(5)
#define MB_ST_FINISH			(6)

#define MB_ROLE_RED				(0)
#define MB_ROLE_BLUE			(1)

#define MB_TD_BG				(0)
#define MB_TD_TOP				(1)
#define MB_TD_BOX1				(2)
#define MB_TD_BOX2				(3)
#define MB_TD_LBL_T				(4)
#define MB_TD_LBL_S				(5)
#define MB_TD_VAL_T				(6)
#define MB_TD_VAL_S				(7)
#define MB_TD_BOT1				(8)
#define MB_TD_BOT2				(9)
#define MB_TD_TIME				(10)
#define MB_TD_COUNT				(11)

new Float:g_MBSpawnBlue[23][4] = {
	{689.2311, 1774.9544, 1191.4384, 181.0129},
	{689.1566, 1773.5452, 1191.4384, 179.7292},
	{689.2310, 1772.2672, 1191.4384, 180.4583},
	{689.2490, 1770.8591, 1191.4384, 178.2859},
	{689.2860, 1768.6019, 1191.4384, 179.0335},
	{689.3211, 1767.0194, 1191.4384, 178.8018},
	{689.3619, 1765.1621, 1191.4384, 180.0247},
	{691.3963, 1766.9812, 1191.4384, 180.2680},
	{691.0980, 1764.5598, 1191.4384, 178.0925},
	{689.0359, 1763.1511, 1191.4384, 180.4754},
	{686.0408, 1763.0667, 1191.4384, 181.4463},
	{685.7962, 1765.0465, 1191.4384, 181.6872},
	{685.7082, 1766.6435, 1191.4384, 181.4628},
	{685.7021, 1768.5079, 1191.4384, 180.9882},
	{685.6185, 1770.6186, 1191.4384, 177.1467},
	{685.6431, 1772.2177, 1191.4384, 176.9126},
	{685.7150, 1774.5541, 1191.4384, 176.9126},
	{685.7823, 1776.3363, 1191.4384, 177.1532},
	{696.0149, 1774.9080, 1191.3839, 174.1937},
	{695.8884, 1772.3939, 1191.3839, 186.3894},
	{695.7172, 1768.7789, 1191.3839, 178.7234},
	{695.5474, 1766.3681, 1191.3839, 176.5099},
	{695.6060, 1763.8099, 1191.3839, 181.3594}
};

new Float:g_MBSpawnRed[16][4] = {
	{825.6427, 1750.1389, 1191.4385, 88.7396},
	{829.6516, 1750.3211, 1191.4385, 90.6938},
	{830.1280, 1750.3167, 1191.4385, 90.2011},
	{830.0041, 1746.5388, 1191.4385, 87.7760},
	{826.8712, 1746.5739, 1191.4385, 88.2608},
	{825.3859, 1746.6912, 1191.4385, 88.2608},
	{822.6452, 1746.6176, 1191.4385, 88.0265},
	{818.9203, 1746.7315, 1191.4385, 87.7858},
	{818.1207, 1749.9677, 1191.4385, 87.7858},
	{817.3914, 1754.7816, 1191.4385, 87.7858},
	{816.4384, 1755.4035, 1191.4385, 91.4098},
	{816.5831, 1758.3619, 1191.4385, 91.4197},
	{819.2595, 1758.4859, 1191.4385, 91.4197},
	{821.5034, 1758.7192, 1191.4385, 91.4197},
	{823.9488, 1758.6379, 1191.4385, 91.4197},
	{826.9960, 1758.2993, 1191.4385, 119.7059}
};

new Float:g_MBCamSpot[4] = {729.6682, 1789.2246, 1197.6806, 133.7339};

new g_MBState;
new g_MBCountdown;
new g_MBPhaseTimer = -1;
new g_MBCount;
new bool:g_MBQueued[MAX_PLAYERS];
new g_MBPid[MB_MAX_PLAYERS] = {-1, ...};
new g_MBSquad[MB_MAX_PLAYERS];
new g_MBName[MB_MAX_PLAYERS][MAX_PLAYER_NAME];
new g_MBKills[MB_MAX_PLAYERS];
new g_MBDeaths[MB_MAX_PLAYERS];
new bool:g_MBLeft[MB_MAX_PLAYERS];
new bool:g_MBAlive[MB_MAX_PLAYERS];
new g_MBSlot[MAX_PLAYERS] = {-1, ...};
new g_MBRole[2];
new g_MBScore[2];
new g_MBRoundNum;
new g_MBTimeLeft;
new g_MBFreezeLeft;
new g_MBNotifyCd[MAX_PLAYERS];
new bool:g_MBRestoreStab[MAX_PLAYERS];
new Float:g_MBHold[MAX_PLAYERS][4];
new g_MBHoldSerial[MAX_PLAYERS];
new g_MBDeadStage[MAX_PLAYERS];
new g_MBDeathSeq[MAX_PLAYERS];
new bool:g_MBLying[MAX_PLAYERS];
new g_MBGuardCd[MAX_PLAYERS];
new g_MBLiveStart;
new g_MBSpecTarget[MAX_PLAYERS];
new bool:g_MBPistolOnly;
new Float:g_MBHP[MAX_PLAYERS];
new bool:g_MBSpectating[MAX_PLAYERS];
new bool:g_MBNeedPrep[MAX_PLAYERS];
new bool:g_MBRestorePending[MAX_PLAYERS];
new bool:g_MBMoved[MAX_PLAYERS];
new Float:g_MBPrepPos[MAX_PLAYERS][4];
new Float:g_MBSavePos[MAX_PLAYERS][4];
new g_MBSaveVW[MAX_PLAYERS];
new g_MBSaveInt[MAX_PLAYERS];
new g_MBSaveSkin[MAX_PLAYERS];
new g_MBSaveColor[MAX_PLAYERS];
new Float:g_MBSaveHP[MAX_PLAYERS];
new Float:g_MBSaveAP[MAX_PLAYERS];
new g_MBSaveWeap[MAX_PLAYERS][13];
new g_MBSaveAmmo[MAX_PLAYERS][13];
new Text:g_MBPanel[MB_TD_COUNT];
new Text:g_MBFreezeTD;

stock Text:MB_MakeBox(Float:x, Float:y, Float:w, Float:h, color)
{
	new Text:td = TextDrawCreate(x, y, "LD_SPAC:white");
	TextDrawTextSize(td, w, h);
	TextDrawAlignment(td, 1);
	TextDrawColor(td, color);
	TextDrawFont(td, 4);
	TextDrawSetShadow(td, 0);
	return td;
}

new Text:g_MBFadeTD = Text:INVALID_TEXT_DRAW;

forward MB_HideFade(playerid);
public MB_HideFade(playerid)
{
	if(IsPlayerConnected(playerid)) TextDrawHideForPlayer(playerid, g_MBFadeTD);
	return 1;
}

stock MB_ShowFade(playerid, ms)
{
	if(g_MBFadeTD == Text:INVALID_TEXT_DRAW) g_MBFadeTD = MB_MakeBox(0.0, 0.0, 640.0, 448.0, 0x000000FF);
	TextDrawShowForPlayer(playerid, g_MBFadeTD);
	SetTimerEx("MB_HideFade", ms, false, "i", playerid);
	return 1;
}

stock Text:MB_MakeText(Float:x, Float:y, text[], Float:lx, Float:ly, align, font)
{
	new Text:td = TextDrawCreate(x, y, text);
	TextDrawLetterSize(td, lx, ly);
	TextDrawAlignment(td, align);
	TextDrawColor(td, -1);
	TextDrawFont(td, font);
	TextDrawSetProportional(td, 1);
	TextDrawSetShadow(td, 0);
	return td;
}

stock MB_CreateTextDraws()
{

	g_MBPanel[MB_TD_BG]    = MB_MakeBox(6.3333, 248.3333, 107.0, 59.0, 0xA52B2AFF);
	g_MBPanel[MB_TD_TOP]   = MB_MakeBox(6.3333, 249.5777, 107.0, 36.0, 0x161614FF);
	g_MBPanel[MB_TD_BOX1]  = MB_MakeBox(89.5, 253.6, 19.8, 9.2, 0x2A2A28FF);
	g_MBPanel[MB_TD_BOX2]  = MB_MakeBox(89.5, 267.4, 19.8, 9.2, 0x2A2A28FF);
	g_MBPanel[MB_TD_LBL_T] = MB_MakeText(10.3332, 252.2221, "КРАСНЫЕ", 0.1699, 1.4879, 1, 2);
	g_MBPanel[MB_TD_LBL_S] = MB_MakeText(10.3332, 266.7406, "СИНИЕ", 0.1699, 1.4879, 1, 2);
	g_MBPanel[MB_TD_VAL_T] = MB_MakeText(99.4, 252.6, "0", 0.2022, 1.4920, 2, 2);
	g_MBPanel[MB_TD_VAL_S] = MB_MakeText(99.4, 266.9, "0", 0.2022, 1.4920, 2, 2);
	g_MBPanel[MB_TD_BOT1]  = MB_MakeBox(6.3333, 295.2074, 107.0, 5.0, 0x161614FF);
	g_MBPanel[MB_TD_BOT2]  = MB_MakeBox(6.3333, 301.0148, 107.0, 6.0, 0x161614FF);
	g_MBPanel[MB_TD_TIME]  = MB_MakeText(59.8, 284.9925, "3:00", 0.2253, 1.0524, 2, 1);

	g_MBFreezeTD = TextDrawCreate(300.0, 175.0, "10");
	TextDrawAlignment(g_MBFreezeTD, 2);
	TextDrawLetterSize(g_MBFreezeTD, 0.9, 3.6);
	TextDrawColor(g_MBFreezeTD, 0xFF2020FF);
	TextDrawBackgroundColor(g_MBFreezeTD, 0x000000FF);
	TextDrawFont(g_MBFreezeTD, 3);
	TextDrawSetOutline(g_MBFreezeTD, 2);
	TextDrawSetProportional(g_MBFreezeTD, 1);
	TextDrawSetShadow(g_MBFreezeTD, 0);

	return 1;
}

stock MB_ShowPanel(playerid)
{
	for(new i; i < MB_TD_COUNT; i++)
		TextDrawShowForPlayer(playerid, g_MBPanel[i]);
	return 1;
}

stock MB_HidePanel(playerid)
{
	for(new i; i < MB_TD_COUNT; i++)
		TextDrawHideForPlayer(playerid, g_MBPanel[i]);
	TextDrawHideForPlayer(playerid, g_MBFreezeTD);
	return 1;
}

stock MB_UpdatePanelTimer(sec)
{
	if(sec < 0) sec = 0;
	new str[16];
	format(str, sizeof(str), "%d:%02d", sec / 60, sec % 60);
	TextDrawSetString(g_MBPanel[MB_TD_TIME], str);
	return 1;
}

stock MB_FindSquadByRole(role)
{
	return (g_MBRole[0] == role) ? 0 : 1;
}

stock MB_UpdatePanel()
{
	new tSq = MB_FindSquadByRole(MB_ROLE_RED);
	new sSq = 1 - tSq;
	new str[16];

	format(str, sizeof(str), "%d", g_MBScore[tSq]);
	TextDrawSetString(g_MBPanel[MB_TD_VAL_T], str);

	format(str, sizeof(str), "%d", g_MBScore[sSq]);
	TextDrawSetString(g_MBPanel[MB_TD_VAL_S], str);

	MB_UpdatePanelTimer(g_MBTimeLeft);
	return 1;
}

stock MB_UpdateFreezeTD()
{
	new str[8];
	format(str, sizeof(str), "%d", g_MBFreezeLeft);
	TextDrawSetString(g_MBFreezeTD, str);
	return 1;
}

stock MB_IsMatchRunning()
{
	return (g_MBState != MB_ST_IDLE) ? 1 : 0;
}

stock MB_IsPlayerInMatch(playerid)
{
	return (g_MBState != MB_ST_IDLE && g_MBSlot[playerid] != -1) ? 1 : 0;
}

stock MB_Notify(playerid, text[])
{
	ShowNotificationSile(playerid, 2, 5, 0, 0, text, "");
	return 1;
}

stock MB_NotifyAll(text[])
{
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] == -1) continue;
		MB_Notify(g_MBPid[s], text);
	}
	return 1;
}

stock MB_SetHealth(playerid, Float:hp)
{
	g_MBHP[playerid] = hp;
	SetPlayerData(playerid, P_HEALTH, hp);
	SetPlayerHealth(playerid, hp);
	return 1;
}

stock MB_ShuffleArray(arr[], size)
{
	for(new i = size - 1; i > 0; i--)
	{
		new j = random(i + 1);
		new t = arr[i];
		arr[i] = arr[j];
		arr[j] = t;
	}
	return 1;
}

stock MB_GetAlive(role)
{
	new c;
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] == -1 || !g_MBAlive[s]) continue;
		if(g_MBRole[g_MBSquad[s]] != role) continue;
		c++;
	}
	return c;
}

stock MB_CountConnectedSquad(squad)
{
	new c;
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] == -1) continue;
		if(g_MBSquad[s] == squad) c++;
	}
	return c;
}

stock MB_KillPhaseTimer()
{
	if(g_MBPhaseTimer != -1)
	{
		KillTimer(g_MBPhaseTimer);
		g_MBPhaseTimer = -1;
	}
	return 1;
}

stock MB_CountConnectedAll()
{
	new c;
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] != -1) c++;
	}
	return c;
}

stock MB_HoldApply(playerid)
{
	SetPlayerInterior(playerid, MB_INTERIOR);
	SetPlayerVirtualWorld(playerid, MB_WORLD);
	SetPlayerPos(playerid, g_MBHold[playerid][0], g_MBHold[playerid][1], g_MBHold[playerid][2]);
	SetPlayerFacingAngle(playerid, g_MBHold[playerid][3]);
	SetCameraBehindPlayer(playerid);
	return 1;
}

stock MB_SetHold(playerid, Float:x, Float:y, Float:z, Float:a)
{
	g_MBHold[playerid][0] = x;
	g_MBHold[playerid][1] = y;
	g_MBHold[playerid][2] = z;
	g_MBHold[playerid][3] = a;
	g_MBHoldSerial[playerid]++;

	MB_HoldApply(playerid);
	SetTimerEx("MB_HoldTimer", 200, false, "ii", playerid, g_MBHoldSerial[playerid]);
	SetTimerEx("MB_HoldTimer", 650, false, "ii", playerid, g_MBHoldSerial[playerid]);
	return 1;
}

forward MB_HoldTimer(playerid, serial);
public MB_HoldTimer(playerid, serial)
{
	if(!IsPlayerConnected(playerid) || serial != g_MBHoldSerial[playerid]) return 1;
	if(g_MBSlot[playerid] == -1 || !g_MBMoved[playerid]) return 1;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_START || g_MBState == MB_ST_FINISH) return 1;

	MB_HoldApply(playerid);
	return 1;
}

stock MB_PrepPlayer(playerid)
{
	new slot = g_MBSlot[playerid];
	if(slot == -1) return 0;

	g_MBDeadStage[playerid] = 0;
	g_MBLying[playerid] = false;
	g_MBNeedPrep[playerid] = false;
	new role = g_MBRole[g_MBSquad[slot]];

	if(IsPlayerInAnyVehicle(playerid))
		RemovePlayerFromVehicle(playerid);

	if(role == MB_ROLE_RED)
	{
		SetPlayerSkin(playerid, MB_SKIN_RED);
		SetPlayerColor(playerid, MB_COLOR_RED);
	}
	else
	{
		SetPlayerSkin(playerid, MB_SKIN_BLUE);
		SetPlayerColor(playerid, MB_COLOR_BLUE);
	}

	MB_SetHealth(playerid, 100.0);
	SetPlayerArmour(playerid, 0.0);

	ResetPlayerWeapons(playerid);
	if(g_MBAlive[slot])
		MB_GiveLoadout(playerid);
	g_MBGuardCd[playerid] = 0;

	ClearAnimations(playerid);
	TogglePlayerControllable(playerid, false);
	MB_SetHold(playerid, g_MBPrepPos[playerid][0], g_MBPrepPos[playerid][1], g_MBPrepPos[playerid][2], g_MBPrepPos[playerid][3]);
	return 1;
}

stock MB_SetSpawnInfoAt(playerid, Float:x, Float:y, Float:z, Float:a)
{
	new slot = g_MBSlot[playerid];
	if(slot == -1) return 0;

	new skin = (g_MBRole[g_MBSquad[slot]] == MB_ROLE_RED) ? MB_SKIN_RED : MB_SKIN_BLUE;
	SetSpawnInfo(playerid, 0, skin, x, y, z, a, 0, 0, 0, 0, 0, 0);
	return 1;
}

forward MB_RestoreStabilize(playerid);
public MB_RestoreStabilize(playerid)
{
	if(!IsPlayerConnected(playerid) || !g_MBRestoreStab[playerid]) return 1;
	g_MBRestoreStab[playerid] = false;

	SetPlayerInterior(playerid, g_MBSaveInt[playerid]);
	SetPlayerVirtualWorld(playerid, g_MBSaveVW[playerid]);
	SetPlayerPos(playerid, g_MBSavePos[playerid][0], g_MBSavePos[playerid][1], g_MBSavePos[playerid][2]);
	SetPlayerFacingAngle(playerid, g_MBSavePos[playerid][3]);
	SetCameraBehindPlayer(playerid);
	return 1;
}

stock MB_StartLive()
{
	printf("[TB] round %d: live", g_MBRoundNum);
	g_MBState = MB_ST_LIVE;
	g_MBLiveStart = GetTickCount();

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;

		TextDrawHideForPlayer(p, g_MBFreezeTD);
		if(g_MBAlive[s])
			TogglePlayerControllable(p, true);
	}
	MB_UpdatePanelTimer(g_MBTimeLeft);
	return 1;
}

stock MB_ArenaGuard(playerid)
{
	new st = GetPlayerState(playerid);
	if(st == PLAYER_STATE_WASTED || st == PLAYER_STATE_SPECTATING) return 0;

	if(GetPlayerInterior(playerid) != MB_INTERIOR) SetPlayerInterior(playerid, MB_INTERIOR);
	if(GetPlayerVirtualWorld(playerid) != MB_WORLD) SetPlayerVirtualWorld(playerid, MB_WORLD);

	new Float:x, Float:y, Float:z;
	GetPlayerPos(playerid, x, y, z);
	if(z < 1100.0 && g_MBDeadStage[playerid] != 4)
	{

		printf("[TB] player %d fell below the map, returning", playerid);
		if(g_MBDeadStage[playerid] == 3)
			MB_CameraMode(playerid);
		else
			MB_SetHold(playerid, g_MBPrepPos[playerid][0], g_MBPrepPos[playerid][1], g_MBPrepPos[playerid][2], g_MBPrepPos[playerid][3]);
	}
	return 1;
}

forward MB_ForceRespawn(playerid, seq);
public MB_ForceRespawn(playerid, seq)
{
	if(!IsPlayerConnected(playerid) || g_MBSlot[playerid] == -1) return 1;
	if(g_MBDeadStage[playerid] != 1 || seq != g_MBDeathSeq[playerid]) return 1;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_FINISH) return 1;

	if(GetPlayerState(playerid) == PLAYER_STATE_WASTED)
		SpawnPlayer(playerid);
	return 1;
}

stock MB_HasAliveAlly(playerid)
{
	new slot = g_MBSlot[playerid];
	if(slot == -1) return 0;

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(s == slot || g_MBPid[s] == -1 || !g_MBAlive[s]) continue;
		if(g_MBSquad[s] == g_MBSquad[slot]) return 1;
	}
	return 0;
}

stock MB_SpectateTarget(playerid)
{
	new slot = g_MBSlot[playerid];
	if(slot == -1) return 0;

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(s == slot || p == -1 || !g_MBAlive[s] || g_MBSquad[s] != g_MBSquad[slot]) continue;

		if(p != g_MBSpecTarget[playerid])
		{
			g_MBSpecTarget[playerid] = p;
			SetPlayerInterior(playerid, MB_INTERIOR);
			SetPlayerVirtualWorld(playerid, MB_WORLD);
			PlayerSpectatePlayer(playerid, p);
		}
		return 1;
	}
	return 0;
}

stock MB_CameraMode(playerid)
{
	g_MBDeadStage[playerid] = 3;
	g_MBHoldSerial[playerid]++;

	TogglePlayerControllable(playerid, false);
	SetPlayerInterior(playerid, MB_INTERIOR);
	SetPlayerVirtualWorld(playerid, MB_WORLD);
	SetPlayerPos(playerid, g_MBCamSpot[0], g_MBCamSpot[1], g_MBCamSpot[2]);
	SetPlayerFacingAngle(playerid, g_MBCamSpot[3]);
	MB_ApplyCamera(playerid);
	return 1;
}

stock MB_ApplyCamera(playerid)
{
	new Float:lx = g_MBCamSpot[0] - floatsin(g_MBCamSpot[3], degrees) * 10.0;
	new Float:ly = g_MBCamSpot[1] + floatcos(g_MBCamSpot[3], degrees) * 10.0;
	SetPlayerCameraPos(playerid, g_MBCamSpot[0], g_MBCamSpot[1], g_MBCamSpot[2]);
	SetPlayerCameraLookAt(playerid, lx, ly, g_MBCamSpot[2] - 2.0);
	return 1;
}

forward MB_SpawnFallback(playerid, seq);
public MB_SpawnFallback(playerid, seq)
{
	if(!IsPlayerConnected(playerid) || g_MBSlot[playerid] == -1) return 1;
	if((g_MBDeadStage[playerid] != 4 && g_MBDeadStage[playerid] != 5) || seq != g_MBDeathSeq[playerid]) return 1;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_FINISH) return 1;

	SpawnPlayer(playerid);
	return 1;
}

stock MB_HandleSpawn(playerid)
{
	if(g_MBRestorePending[playerid])
	{
		g_MBRestorePending[playerid] = false;
		MB_RestorePlayer(playerid);
		g_MBRestoreStab[playerid] = true;
		SetTimerEx("MB_RestoreStabilize", 400, false, "i", playerid);
		return 1;
	}

	new slot = g_MBSlot[playerid];
	if(slot == -1 || !g_MBMoved[playerid]) return 0;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_START || g_MBState == MB_ST_FINISH) return 0;

	new stage = g_MBDeadStage[playerid];
	new role = g_MBRole[g_MBSquad[slot]];

	SetPlayerSkin(playerid, (role == MB_ROLE_RED) ? MB_SKIN_RED : MB_SKIN_BLUE);
	MB_SetHealth(playerid, 100.0);
	SetPlayerArmour(playerid, 0.0);
	ResetPlayerWeapons(playerid);
	TogglePlayerControllable(playerid, false);
	ClearAnimations(playerid);
	g_MBDeathSeq[playerid]++;

	if(stage == 1 || stage == 5)
	{

		if(stage == 5)
		{
			g_MBHold[playerid][0] = g_MBCamSpot[0];
			g_MBHold[playerid][1] = g_MBCamSpot[1];
			g_MBHold[playerid][2] = g_MBCamSpot[2];
			g_MBHold[playerid][3] = g_MBCamSpot[3];
		}
		MB_SetHold(playerid, g_MBHold[playerid][0], g_MBHold[playerid][1], g_MBHold[playerid][2], g_MBHold[playerid][3]);
		SetTimerEx("MB_DeadAfterSpawn", 700, false, "ii", playerid, g_MBDeathSeq[playerid]);
		return 1;
	}

	g_MBDeadStage[playerid] = 4;
	MB_SetHold(playerid, g_MBPrepPos[playerid][0], g_MBPrepPos[playerid][1], g_MBPrepPos[playerid][2], g_MBPrepPos[playerid][3]);
	SetTimerEx("MB_AfterSpawnPrep", 700, false, "ii", playerid, g_MBDeathSeq[playerid]);
	return 1;
}

forward MB_DeadAfterSpawn(playerid, seq);
public MB_DeadAfterSpawn(playerid, seq)
{
	if(!IsPlayerConnected(playerid) || g_MBSlot[playerid] == -1) return 1;
	new stage = g_MBDeadStage[playerid];
	if((stage != 1 && stage != 5) || seq != g_MBDeathSeq[playerid]) return 1;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_START || g_MBState == MB_ST_FINISH) return 1;

	g_MBHoldSerial[playerid]++;

	if(stage == 1 && MB_HasAliveAlly(playerid))
	{
		g_MBDeadStage[playerid] = 2;
		g_MBSpecTarget[playerid] = INVALID_PLAYER_ID;
		TogglePlayerSpectating(playerid, true);
		SetPlayerInterior(playerid, MB_INTERIOR);
		SetPlayerVirtualWorld(playerid, MB_WORLD);
		MB_SpectateTarget(playerid);
	}
	else
	{
		MB_CameraMode(playerid);
	}
	return 1;
}

forward MB_AfterSpawnPrep(playerid, seq);
public MB_AfterSpawnPrep(playerid, seq)
{
	if(!IsPlayerConnected(playerid) || g_MBSlot[playerid] == -1) return 1;
	if(g_MBDeadStage[playerid] != 4 || seq != g_MBDeathSeq[playerid]) return 1;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_FINISH) return 1;

	MB_PrepPlayer(playerid);
	return 1;
}

stock MB_RestorePlayer(playerid)
{
	SetPlayerInterior(playerid, g_MBSaveInt[playerid]);
	SetPlayerVirtualWorld(playerid, g_MBSaveVW[playerid]);
	SetPlayerPos(playerid, g_MBSavePos[playerid][0], g_MBSavePos[playerid][1], g_MBSavePos[playerid][2]);
	SetPlayerFacingAngle(playerid, g_MBSavePos[playerid][3]);
	SetCameraBehindPlayer(playerid);

	SetPlayerSkin(playerid, g_MBSaveSkin[playerid]);
	SetPlayerColor(playerid, g_MBSaveColor[playerid]);

	ResetPlayerWeapons(playerid);
	for(new w; w < 13; w++)
	{
		if(g_MBSaveWeap[playerid][w] > 0 && g_MBSaveAmmo[playerid][w] > 0)
			GivePlayerWeapon(playerid, g_MBSaveWeap[playerid][w], g_MBSaveAmmo[playerid][w]);
	}

	MB_SetHealth(playerid, g_MBSaveHP[playerid]);
	SetPlayerArmour(playerid, g_MBSaveAP[playerid]);

	TogglePlayerControllable(playerid, true);
	ClearAnimations(playerid);
	return 1;
}

forward MB_RestoreFallback(playerid);
public MB_RestoreFallback(playerid)
{
	if(!IsPlayerConnected(playerid)) return 1;
	if(g_MBRestorePending[playerid])
	{
		g_MBRestorePending[playerid] = false;
		MB_RestorePlayer(playerid);
	}
	return 1;
}

stock MB_QueueCount()
{
	new c;
	for(new i; i < MAX_PLAYERS; i++)
	{
		if(g_MBQueued[i] && IsPlayerConnected(i)) c++;
	}
	return c;
}

stock MB_IsQueued(playerid)
{
	return g_MBQueued[playerid] ? 1 : 0;
}

stock MB_Join(playerid)
{
	if(g_MBQueued[playerid]) return 0;
	g_MBQueued[playerid] = true;
	if(g_MBState == MB_ST_IDLE && MB_QueueCount() >= MB_MIN_PLAYERS)
		g_MBCountdown = (MB_QueueCount() >= MB_MAX_PLAYERS) ? 1 : MB_START_DELAY;
	return 1;
}

stock MB_Leave(playerid)
{
	if(!g_MBQueued[playerid]) return 0;
	g_MBQueued[playerid] = false;
	if(g_MBState == MB_ST_IDLE && MB_QueueCount() < MB_MIN_PLAYERS)
		g_MBCountdown = 0;
	return 1;
}

stock MB_ResetMatchData()
{
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		g_MBPid[s] = -1;
		g_MBSquad[s] = 0;
		g_MBName[s][0] = EOS;
		g_MBKills[s] = 0;
		g_MBDeaths[s] = 0;
		g_MBLeft[s] = false;
		g_MBAlive[s] = false;
	}
	g_MBCount = 0;
	g_MBScore[0] = 0;
	g_MBScore[1] = 0;
	g_MBRole[0] = MB_ROLE_RED;
	g_MBRole[1] = MB_ROLE_BLUE;
	g_MBRoundNum = 0;
	g_MBTimeLeft = MB_ROUND_TIME;
	g_MBFreezeLeft = MB_FREEZE_TIME;
	return 1;
}

stock MB_Init()
{
	MB_ResetMatchData();
	MB_CreateTextDraws();
	SetTimer("MB_Tick", 1000, true);
	SetTimer("MB_GuardTick", 250, true);
	return 1;
}

forward MB_Tick();
public MB_Tick()
{
	switch(g_MBState)
	{
		case MB_ST_IDLE:
		{
			if(g_MBCountdown > 0)
			{
				if(MB_QueueCount() < MB_MIN_PLAYERS)
				{
					g_MBCountdown = 0;
				}
				else
				{
					g_MBCountdown--;
					if(g_MBCountdown == 0)
						MB_Begin();
				}
			}
		}
		case MB_ST_FREEZE:
		{
			g_MBFreezeLeft--;
			if(g_MBFreezeLeft <= 0)
				MB_StartLive();
			else
				MB_UpdateFreezeTD();
		}
		case MB_ST_LIVE:
		{
			MB_CheckRoundEnd();
			if(g_MBState != MB_ST_LIVE) return 1;

			g_MBTimeLeft--;
			MB_UpdatePanelTimer(g_MBTimeLeft);

			if(g_MBTimeLeft <= 0)
			{
				MB_EndRound(-1, "Время раунда вышло");
				return 1;
			}
		}
	}
	return 1;
}

stock MB_SavePlayer(playerid)
{
	GetPlayerPos(playerid, g_MBSavePos[playerid][0], g_MBSavePos[playerid][1], g_MBSavePos[playerid][2]);
	GetPlayerFacingAngle(playerid, g_MBSavePos[playerid][3]);
	g_MBSaveVW[playerid] = GetPlayerVirtualWorld(playerid);
	g_MBSaveInt[playerid] = GetPlayerInterior(playerid);

	g_MBSaveSkin[playerid] = GetPlayerSkin(playerid);
	g_MBSaveColor[playerid] = GetPlayerColor(playerid);
	GetPlayerHealth(playerid, g_MBSaveHP[playerid]);
	GetPlayerArmour(playerid, g_MBSaveAP[playerid]);

	for(new w; w < 13; w++)
		GetPlayerWeaponData(playerid, w, g_MBSaveWeap[playerid][w], g_MBSaveAmmo[playerid][w]);

	g_MBMoved[playerid] = false;
	g_MBDeadStage[playerid] = 0;
	g_MBLying[playerid] = false;
	g_MBGuardCd[playerid] = 0;
	g_MBSpectating[playerid] = false;
	g_MBNeedPrep[playerid] = false;
	g_MBRestorePending[playerid] = false;
	g_MBNotifyCd[playerid] = 0;
	return 1;
}

stock MB_Begin()
{
	MB_ResetMatchData();

	new n;
	for(new i; i < MAX_PLAYERS && n < MB_MAX_PLAYERS; i++)
	{
		if(!IsPlayerConnected(i) || !g_MBQueued[i]) continue;

		g_MBPid[n] = i;
		g_MBSlot[i] = n;
		GetPlayerName(i, g_MBName[n], MAX_PLAYER_NAME);
		g_MBAlive[n] = true;
		MB_SavePlayer(i);
		n++;
	}
	g_MBCount = n;

	if(n < MB_MIN_PLAYERS)
	{
		for(new s; s < n; s++)
			g_MBSlot[g_MBPid[s]] = -1;
		MB_ResetMatchData();
		g_MBCountdown = 0;
		return 0;
	}

	g_MBState = MB_ST_START;
	g_MBCountdown = 0;

	for(new s; s < n; s++)
	{
		MB_ShowFade(g_MBPid[s], MB_FADE_SHOW + MB_FADE_WAIT + MB_FADE_HIDE);
		EventDacha_OnFrostBattleStart(g_MBPid[s]);
	}

	MB_KillPhaseTimer();
	g_MBPhaseTimer = SetTimer("MB_OnFadeMid", MB_T_FADE_MID, false);
	return 1;
}

stock MB_AssignTeams()
{
	new order[MB_MAX_PLAYERS], n;
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] == -1) continue;
		order[n++] = s;
	}
	MB_ShuffleArray(order, n);

	new s0 = n / 2;
	if(n % 2 == 1 && random(2) == 0)
		s0++;

	for(new i; i < n; i++)
		g_MBSquad[order[i]] = (i < s0) ? 0 : 1;

	g_MBRole[0] = MB_ROLE_RED;
	g_MBRole[1] = MB_ROLE_BLUE;
	return 1;
}

forward MB_OnFadeMid();
public MB_OnFadeMid()
{
	g_MBPhaseTimer = -1;

	if(g_MBCount < 1 || MB_CountConnectedAll() < 2)
	{
		MB_FinishGame(-1);
		return 1;
	}

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;
		MB_ShowPanel(p);
	}

	MB_AssignTeams();
	if(MB_CountConnectedSquad(0) == 0 || MB_CountConnectedSquad(1) == 0)
	{
		MB_FinishGame(-1);
		return 1;
	}

	MB_PlaceAll();
	g_MBState = MB_ST_PREP;

	g_MBPhaseTimer = SetTimer("MB_OnFadeEnd", MB_T_FADE_END, false);
	return 1;
}

stock MB_PlaceAll()
{
	g_MBRoundNum++;
	g_MBPistolOnly = (g_MBRoundNum == 1);
	g_MBTimeLeft = MB_ROUND_TIME;
	g_MBFreezeLeft = MB_FREEZE_TIME;
	MB_UpdatePanel();

	new idxR[sizeof(g_MBSpawnRed)];
	new idxB[sizeof(g_MBSpawnBlue)];
	for(new i; i < sizeof(idxR); i++) idxR[i] = i;
	for(new i; i < sizeof(idxB); i++) idxB[i] = i;
	MB_ShuffleArray(idxR, sizeof(idxR));
	MB_ShuffleArray(idxB, sizeof(idxB));

	new cR, cB;
	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;

		g_MBAlive[s] = true;
		g_MBNotifyCd[p] = 0;
		g_MBMoved[p] = true;

		new k;
		if(g_MBRole[g_MBSquad[s]] == MB_ROLE_RED)
		{
			k = idxR[cR % sizeof(idxR)];
			cR++;
			g_MBPrepPos[p][0] = g_MBSpawnRed[k][0];
			g_MBPrepPos[p][1] = g_MBSpawnRed[k][1];
			g_MBPrepPos[p][2] = g_MBSpawnRed[k][2];
			g_MBPrepPos[p][3] = g_MBSpawnRed[k][3];
		}
		else
		{
			k = idxB[cB % sizeof(idxB)];
			cB++;
			g_MBPrepPos[p][0] = g_MBSpawnBlue[k][0];
			g_MBPrepPos[p][1] = g_MBSpawnBlue[k][1];
			g_MBPrepPos[p][2] = g_MBSpawnBlue[k][2];
			g_MBPrepPos[p][3] = g_MBSpawnBlue[k][3];
		}

		MB_SetSpawnInfoAt(p, g_MBPrepPos[p][0], g_MBPrepPos[p][1], g_MBPrepPos[p][2], g_MBPrepPos[p][3]);

		new stage = g_MBDeadStage[p];
		if(stage == 2)
		{
			g_MBDeadStage[p] = 4;
			g_MBDeathSeq[p]++;
			TogglePlayerSpectating(p, false);
			SetTimerEx("MB_SpawnFallback", 1500, false, "ii", p, g_MBDeathSeq[p]);
		}
		else if(stage == 1 || stage == 5 || GetPlayerState(p) == PLAYER_STATE_WASTED)
		{
			g_MBDeadStage[p] = 4;
			g_MBDeathSeq[p]++;
			SpawnPlayer(p);
			SetTimerEx("MB_SpawnFallback", 1500, false, "ii", p, g_MBDeathSeq[p]);
		}
		else
		{
			MB_PrepPlayer(p);
		}
	}
	return 1;
}

forward MB_OnFadeEnd();
public MB_OnFadeEnd()
{
	g_MBPhaseTimer = -1;
	MB_BeginFreeze();
	return 1;
}

stock MB_BeginFreeze()
{
	g_MBState = MB_ST_FREEZE;
	g_MBFreezeLeft = MB_FREEZE_TIME;
	MB_UpdateFreezeTD();

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;
		TextDrawShowForPlayer(p, g_MBFreezeTD);
	}
	return 1;
}

stock MB_CheckRoundEnd()
{
	if(g_MBState != MB_ST_LIVE) return 0;

	new r = MB_GetAlive(MB_ROLE_RED);
	new b = MB_GetAlive(MB_ROLE_BLUE);

	if(r == 0 && b == 0)
		MB_EndRound(-1, "");
	else if(r == 0)
		MB_EndRound(MB_ROLE_BLUE, "");
	else if(b == 0)
		MB_EndRound(MB_ROLE_RED, "");
	return 1;
}

stock MB_EndRound(winRole, reason[])
{
	if(g_MBState != MB_ST_LIVE && g_MBState != MB_ST_FREEZE)
		return 0;

	g_MBState = MB_ST_ROUNDEND;

	if(winRole == MB_ROLE_RED)
		g_MBScore[MB_FindSquadByRole(MB_ROLE_RED)]++;
	else if(winRole == MB_ROLE_BLUE)
		g_MBScore[MB_FindSquadByRole(MB_ROLE_BLUE)]++;

	MB_KillPhaseTimer();
	if(g_MBScore[0] >= MB_ROUNDS_TO_WIN || g_MBScore[1] >= MB_ROUNDS_TO_WIN)
		g_MBPhaseTimer = SetTimer("MB_OnGameOver", MB_T_ROUND_PAUSE, false);
	else
		g_MBPhaseTimer = SetTimer("MB_OnNextRound", MB_T_ROUND_PAUSE, false);

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		if(g_MBPid[s] == -1) continue;
		TextDrawHideForPlayer(g_MBPid[s], g_MBFreezeTD);
	}
	MB_UpdatePanel();

	new msg[128];
	if(winRole == MB_ROLE_RED)
		format(msg, sizeof(msg), "%sРаунд выиграли красные", reason);
	else if(winRole == MB_ROLE_BLUE)
		format(msg, sizeof(msg), "%sРаунд выиграли синие", reason);
	else if(reason[0] != EOS)
		format(msg, sizeof(msg), "%s", reason);
	else
		format(msg, sizeof(msg), "Раунд завершён");
	MB_NotifyAll(msg);
	return 1;
}

forward MB_OnNextRound();
public MB_OnNextRound()
{
	g_MBPhaseTimer = -1;
	if(g_MBState != MB_ST_ROUNDEND) return 1;

	MB_PlaceAll();
	g_MBState = MB_ST_PREP;
	MB_BeginFreeze();
	return 1;
}

forward MB_OnGameOver();
public MB_OnGameOver()
{
	g_MBPhaseTimer = -1;
	new win = (g_MBScore[0] >= MB_ROUNDS_TO_WIN) ? 0 : 1;
	MB_FinishGame(win);
	return 1;
}

stock MB_GiveLoadout(playerid)
{
	GivePlayerWeapon(playerid, MB_WEAPON_PISTOL, MB_WEAPON_AMMO);
	if(!g_MBPistolOnly)
	{
		GivePlayerWeapon(playerid, MB_WEAPON_SHOTGUN, MB_WEAPON_AMMO);
		GivePlayerWeapon(playerid, MB_WEAPON_AK, MB_WEAPON_AMMO);
	}
	return 1;
}

stock MB_WeaponGuard(playerid, slot)
{
	if(g_MBGuardCd[playerid] > 0) g_MBGuardCd[playerid]--;

	new st = GetPlayerState(playerid);
	if(st == PLAYER_STATE_WASTED || st == PLAYER_STATE_SPECTATING) return 0;

	new wid, ammo, bool:extra, bool:any;
	for(new w; w < 13; w++)
	{
		GetPlayerWeaponData(playerid, w, wid, ammo);
		if(wid == 0) continue;
		any = true;
		if(wid == MB_WEAPON_PISTOL) continue;
		if(!g_MBPistolOnly && (wid == MB_WEAPON_SHOTGUN || wid == MB_WEAPON_AK)) continue;
		extra = true;
	}

	if(g_MBGuardCd[playerid] > 0) return 1;

	if(!g_MBAlive[slot])
	{
		if(any)
		{
			ResetPlayerWeapons(playerid);
			g_MBGuardCd[playerid] = 8;
		}
		return 1;
	}

	if(extra)
	{
		ResetPlayerWeapons(playerid);
		MB_GiveLoadout(playerid);
		g_MBGuardCd[playerid] = 8;
	}
	return 1;
}

forward MB_GuardTick();
public MB_GuardTick()
{
	if(g_MBState == MB_ST_IDLE) return 1;

	for(new s; s < MB_MAX_PLAYERS; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;

		if(g_MBMoved[p] && g_MBState >= MB_ST_PREP && g_MBState <= MB_ST_ROUNDEND)
			MB_ArenaGuard(p);

		if(g_MBState == MB_ST_LIVE && g_MBAlive[s])
		{
			new Float:realHp;
			GetPlayerHealth(p, realHp);
			if(realHp < g_MBHP[p])
				g_MBHP[p] = realHp;
			else if(realHp > g_MBHP[p] + 0.5)
			{
				SetPlayerData(p, P_HEALTH, g_MBHP[p]);
				SetPlayerHealth(p, g_MBHP[p]);
			}
		}

		new dstage = g_MBDeadStage[p];
		if(dstage == 2)
		{
			if(GetPlayerInterior(p) != MB_INTERIOR) SetPlayerInterior(p, MB_INTERIOR);
			if(GetPlayerVirtualWorld(p) != MB_WORLD) SetPlayerVirtualWorld(p, MB_WORLD);

			new tg = g_MBSpecTarget[p];
			if(tg == INVALID_PLAYER_ID || !IsPlayerConnected(tg) || g_MBSlot[tg] == -1 || !g_MBAlive[g_MBSlot[tg]])
			{
				g_MBSpecTarget[p] = INVALID_PLAYER_ID;
				if(!MB_SpectateTarget(p))
				{
					g_MBDeadStage[p] = 5;
					g_MBDeathSeq[p]++;
					MB_SetSpawnInfoAt(p, g_MBCamSpot[0], g_MBCamSpot[1], g_MBCamSpot[2], g_MBCamSpot[3]);
					TogglePlayerSpectating(p, false);
					SetTimerEx("MB_SpawnFallback", 1500, false, "ii", p, g_MBDeathSeq[p]);
				}
			}
			continue;
		}
		if(dstage == 3)
		{
			MB_ApplyCamera(p);
			continue;
		}

		if(g_MBState >= MB_ST_PREP && g_MBState <= MB_ST_ROUNDEND)
			MB_WeaponGuard(p, s);
	}
	return 1;
}

stock MB_BlockCommand(playerid)
{
	if(!MB_IsPlayerInMatch(playerid)) return 0;
	ShowNotificationSile(playerid, 2, 5, 0, 0, "Недоступно в данный момент", "");
	return 1;
}

stock MB_HandleDeath(playerid, killerid)
{
	new slot = g_MBSlot[playerid];
	if(slot == -1) return 0;
	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_START || g_MBState == MB_ST_FINISH) return 0;

	new Float:x, Float:y, Float:z, Float:a;
	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);

	g_MBHold[playerid][0] = x;
	g_MBHold[playerid][1] = y;
	g_MBHold[playerid][2] = z + 0.15;
	g_MBHold[playerid][3] = a;
	g_MBDeadStage[playerid] = 1;
	g_MBDeathSeq[playerid]++;
	g_MBHoldSerial[playerid]++;
	MB_SetSpawnInfoAt(playerid, x, y, z + 0.15, a);
	SetTimerEx("MB_ForceRespawn", 4500, false, "ii", playerid, g_MBDeathSeq[playerid]);

	if(g_MBAlive[slot])
	{
		g_MBAlive[slot] = false;
		g_MBDeaths[slot]++;
		if(killerid >= 0 && killerid < MAX_PLAYERS && killerid != playerid && IsPlayerConnected(killerid))
		{
			new ks = g_MBSlot[killerid];
			if(ks != -1 && g_MBSquad[ks] != g_MBSquad[slot])
				g_MBKills[ks]++;
		}
		MB_CheckRoundEnd();
	}
	return 1;
}

stock MB_FinishGame(winSquad)
{
	g_MBState = MB_ST_FINISH;
	MB_KillPhaseTimer();

	for(new s; s < g_MBCount; s++)
	{
		new p = g_MBPid[s];
		if(p == -1) continue;

		MB_HidePanel(p);

		if(g_MBMoved[p])
		{
			SetSpawnInfo(p, 0, g_MBSaveSkin[p], g_MBSavePos[p][0], g_MBSavePos[p][1], g_MBSavePos[p][2], g_MBSavePos[p][3], 0, 0, 0, 0, 0, 0);

			if(g_MBDeadStage[p] == 2)
			{
				g_MBRestorePending[p] = true;
				TogglePlayerSpectating(p, false);
				SetTimerEx("MB_RestoreFallback", 800, false, "i", p);
			}
			else if(GetPlayerState(p) == PLAYER_STATE_WASTED)
			{
				g_MBRestorePending[p] = true;
				SpawnPlayer(p);
				SetTimerEx("MB_RestoreFallback", 800, false, "i", p);
			}
			else
			{
				MB_RestorePlayer(p);
			}
		}

		new result = -1;
		if(winSquad == -1)
			MB_Notify(p, "Игра отменена");
		else if(g_MBSquad[s] == winSquad)
		{
			result = 1;
			MB_Notify(p, "Ваша команда победила!");
		}
		else
		{
			result = 0;
			MB_Notify(p, "Ваша команда проиграла");
		}

		g_MBDeadStage[p] = 0;
		g_MBLying[p] = false;
		g_MBSlot[p] = -1;
		g_MBQueued[p] = false;
		g_MBNeedPrep[p] = false;
		g_MBMoved[p] = false;

		EventDacha_OnFrostBattleResult(p, result);
	}

	MB_ResetMatchData();
	g_MBCountdown = 0;
	g_MBState = MB_ST_IDLE;
	return 1;
}

stock MB_OnDisconnect(playerid)
{
	g_MBQueued[playerid] = false;

	new slot = g_MBSlot[playerid];
	if(slot == -1)
	{
		if(g_MBState == MB_ST_IDLE && MB_QueueCount() < MB_MIN_PLAYERS)
			g_MBCountdown = 0;
		return 0;
	}

	if(g_MBMoved[playerid])
		MB_RestorePlayer(playerid);

	g_MBLeft[slot] = true;
	g_MBPid[slot] = -1;
	g_MBAlive[slot] = false;
	g_MBSlot[playerid] = -1;
	g_MBSpectating[playerid] = false;
	g_MBNeedPrep[playerid] = false;
	g_MBRestorePending[playerid] = false;
	g_MBMoved[playerid] = false;
	g_MBDeadStage[playerid] = 0;
	g_MBLying[playerid] = false;

	if(g_MBState == MB_ST_IDLE || g_MBState == MB_ST_START || g_MBState == MB_ST_FINISH)
		return 1;

	new c0 = MB_CountConnectedSquad(0);
	new c1 = MB_CountConnectedSquad(1);

	if(c0 == 0 && c1 == 0)
		MB_FinishGame(-1);
	else if(c0 == 0)
		MB_FinishGame(1);
	else if(c1 == 0)
		MB_FinishGame(0);
	else
		MB_CheckRoundEnd();
	return 1;
}

stock bool:MB_CanHit(attackerid, targetid)
{
	if(g_MBState != MB_ST_LIVE) return false;
	new as = g_MBSlot[attackerid];
	new ts = g_MBSlot[targetid];
	if(as == -1 || ts == -1) return false;
	if(!g_MBAlive[as] || !g_MBAlive[ts]) return false;
	return g_MBSquad[as] != g_MBSquad[ts];
}

stock MB_ApplyHit(attackerid, targetid, Float:damage)
{
	if(damage > 200.0) damage = 200.0;
	new Float:hp = g_MBHP[targetid] - damage;
	if(hp < 0.0) hp = 0.0;
	g_MBHP[targetid] = hp;
	if(hp <= 0.0) SetPVarInt(targetid, "server_death_killer", attackerid + 1);
	SetPlayerData(targetid, P_HEALTH, hp);
	SetPlayerHealth(targetid, hp);
	return 1;
}
