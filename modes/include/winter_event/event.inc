#if defined _event_inc_included
#endinput
#endif
#define _event_inc_included

#define HOLIDAY_GUI_ID              (30)
#define HOLIDAY_MAX_REWARD_LEVEL    (50)
#define HOLIDAY_MAX_GAIN_LEVEL      (30)
#define HOLIDAY_OFFER_COST_BC       (239)
#define HOLIDAY_OFFER_VALUE_KEYS    (1000)
#define HOLIDAY_BP_LIMIT_BONUS      (2000)

#define HE_T_BUY_KEYS               (1)
#define HE_T_GAIN_UPGRADE           (2)
#define HE_T_BP_OFFER               (3)
#define HE_T_SCREEN                 (5)
#define HE_T_CLAIM_REWARD           (6)
#define HE_T_BUY_BC                 (7)
#define HE_T_LAST_CHANCE            (8)

#define HE_SCR_MAIN                 (1)
#define HE_SCR_TASKS                (2)
#define HE_SCR_RATING               (3)
#define HE_SCR_GAMES                (4)

#define HE_REWARD_EXP               (1)
#define HE_REWARD_MONEY             (2)
#define HE_REWARD_BC                (3)
#define HE_REWARD_CASE              (4)
#define HE_REWARD_VEHICLE           (5)
#define HE_REWARD_VIP               (9)
#define HE_REWARD_BP_EXP            (10)
#define HE_REWARD_ITEM              (11)
#define HE_REWARD_DUST              (21)

#define HOLIDAY_REWARD_ITEM_BASE    (6000)

#define HE_TASKS_MAX                (10)
#define HE_SPAWN_NPC_COUNT          (6)

enum E_HOLIDAY_PLAYER
{
bool:heLoaded,
heLevel,
heProgress,
heKeys,
heGainLevel,
heKeysEarnedToday,
heKeysTotal,
hePremium,
heScreen,
bool:heRewardClaimed,
heClaimedLvl,
heTaskProg[HE_TASKS_MAX+1],
heTaskDone[HE_TASKS_MAX+1]
}
new g_Holiday[MAX_PLAYERS][E_HOLIDAY_PLAYER];
new bool:g_HolidayPendingOpen[MAX_PLAYERS];

new bool:g_EventTablesReady = false;
new bool:g_EventWorldInited = false;

new g_HeLevelCost[HOLIDAY_MAX_REWARD_LEVEL + 1] = {
0,1000,1300,1450,1600,1900,2050,2200,2350,2500,
2650,2800,2950,3100,3400,3550,3700,3850,4000,4400,
4600,4800,5200,5400,5600,5850,6100,6350,6600,6850,
7100,7700,8000,8300,8600,8900,9500,9800,10100,10800,
11150,11500,12000,12500,13500,14000,14500,16000,16750,17500,
18250
};

new g_HeLevelType[HOLIDAY_MAX_REWARD_LEVEL + 1] = {
0,3,10,21,4,2,10,4,11,3,
1,10,21,4,2,10,4,4,3,10,
21,4,2,10,4,11,3,1,10,21,
4,2,10,4,11,3,10,21,4,2,
10,4,4,3,10,21,4,2,10,4,
5
};

new g_HeLevelCount[HOLIDAY_MAX_REWARD_LEVEL + 1] = {
0,5,1000,10,1,10000,1000,1,1,5,
5,1000,10,1,20000,1000,1,2,10,1000,
15,1,30000,1000,1,5500068,10,5,1000,15,
1,40000,1000,1,1,10,1000,20,1,300000,
1000,1,1,10,1000,20,1,1000000,1000,1,
0
};

new g_HeLevelInternal[HOLIDAY_MAX_REWARD_LEVEL + 1] = {
0,0,0,0,2,0,0,1,1050,0,
0,0,0,2,0,0,1,2,0,0,
0,3,0,0,1,134,0,0,0,0,
18,0,0,1,1051,0,0,0,18,0,
0,1,19,0,0,0,5,0,0,1,
28715
};

new g_HeGainLimit[HOLIDAY_MAX_GAIN_LEVEL + 1] = {
1000,1050,1100,1150,1200,1300,1350,1400,1500,1550,
1600,1700,1800,1850,1950,2050,2150,2250,2350,2450,
2550,2700,2800,2950,3050,3200,3350,3500,3650,3850,
4000
};

new g_HeGainCost[HOLIDAY_MAX_GAIN_LEVEL + 1] = {
0,4900,9900,14900,19900,24900,29900,34900,39900,44900,
49900,54900,59900,64900,69900,74900,79900,84900,89900,94900,
99900,104900,109900,114900,119900,124900,129900,134900,139900,144900,
149900
};

new g_HeGainGift[HOLIDAY_MAX_GAIN_LEVEL + 1] = {
0,200,250,350,450,550,650,750,850,950,
1050,1200,1300,1400,1550,1650,1800,1900,2050,2200,
2350,2500,2650,2800,2950,3100,3300,3450,3650,3800,
4000
};

new g_HeTaskType[HE_TASKS_MAX + 1]  = {0, 1,1,1,1,1,1, 2,2,2,2};
new g_HeTaskNeed[HE_TASKS_MAX + 1]  = {0, 10,1,10,20,50000,10000, 1,1,1,1};
new g_HeTaskAward[HE_TASKS_MAX + 1] = {0, 5000,10000,10000,5000,5000,10000, 500,500,500,500};
new g_HeTaskBtn[HE_TASKS_MAX + 1]   = {0, 3,3,4,5,5,2, 5,5,5,3};

stock Holiday_GetRewardInventoryData(itemid, name[], name_len, &type, &internal, &count, &rarity, &price)
{
name[0] = EOS;
type = 0; internal = 0; count = 0; rarity = 1; price = 0;

new lvl = itemid - HOLIDAY_REWARD_ITEM_BASE;
if(lvl < 1 || lvl > HOLIDAY_MAX_REWARD_LEVEL) return 0;

type = g_HeLevelType[lvl];
internal = g_HeLevelInternal[lvl];
count = g_HeLevelCount[lvl];

switch(type)
{
	case HE_REWARD_EXP:     { format(name, name_len, "%d EXP", count); rarity = 1; }
	case HE_REWARD_MONEY:   { format(name, name_len, "%d RUB", count); rarity = 1; }
	case HE_REWARD_BC:      { format(name, name_len, "%d BC", count); rarity = 2; }
	case HE_REWARD_CASE:    { format(name, name_len, "CASE X%d", count); rarity = 2; }
	case HE_REWARD_VEHICLE: { format(name, name_len, "VEHICLE"); rarity = 4; }
	case HE_REWARD_VIP:     { format(name, name_len, "VIP %dH", count); rarity = 3; }
	case HE_REWARD_BP_EXP:  { format(name, name_len, "%d BP EXP", count); rarity = 2; }
	case HE_REWARD_ITEM:
	{
		if(internal == 134) format(name, name_len, "SKIN");
		else format(name, name_len, "ITEM");
		rarity = 3;
	}
	case HE_REWARD_DUST:    { format(name, name_len, "DUST X%d", count); rarity = 2; }
	default: return 0;
}
return 1;
}

new Float:g_HeHubPos[4] = {-1358.84, -317.67, 257.77, 234.0};
new g_HeHubActor = -1;
new Text3D:g_HeHubLabel = Text3D:-1;
new g_HeHubPickup = -1;

new Float:g_HeSpawnPos[HE_SPAWN_NPC_COUNT][4] = {
{-2677.03, 1975.19, 4.56, 336.14},
{2748.614, -2439.04, 21.781, 83.31},
{824.2478, 779.9888, 13.1397, 248.2005},
{-2416.5244, 189.2349, 26.0951, 0.5719},
{1815.92, 2505.65, 14.68, 38.0},
{-2168.93, 1565.15, 9.88, 258.0}
};
new g_HeSpawnActor[HE_SPAWN_NPC_COUNT];
new Text3D:g_HeSpawnLabel[HE_SPAWN_NPC_COUNT];
new g_HeSpawnPickup[HE_SPAWN_NPC_COUNT];

new Float:g_HeGreenZone[3] = {-1382.75, -270.95, 219.45};

stock EventDacha_DbCheck(const tag[], ignoreErr = 0)
{
new err = mysql_errno(mysql);
if(err != 0 && err != ignoreErr)
printf("[Event][DB] %s FAILED errno=%d", tag, err);
return err;
}

stock EventDacha_CreateTables()
{
new query[1024];
query[0] = EOS;
strcat(query, "CREATE TABLE IF NOT EXISTS holiday_event_players (");
strcat(query, "account_id INT NOT NULL,");
strcat(query, "level INT NOT NULL DEFAULT 0,");
strcat(query, "progress INT NOT NULL DEFAULT 0,");
strcat(query, "keys_bal INT NOT NULL DEFAULT 0,");
strcat(query, "keys_total INT NOT NULL DEFAULT 0,");
strcat(query, "gain_level INT NOT NULL DEFAULT 0,");
strcat(query, "keys_today INT NOT NULL DEFAULT 0,");
strcat(query, "day_stamp INT NOT NULL DEFAULT 0,");
strcat(query, "tasks VARCHAR(255) NOT NULL DEFAULT '',");
strcat(query, "claimed_lvl INT NOT NULL DEFAULT -1,");
strcat(query, "updated_at INT NOT NULL DEFAULT 0,");
strcat(query, "PRIMARY KEY (account_id)) ENGINE=InnoDB");
mysql_query(mysql, query, false);
EventDacha_DbCheck("create table");

mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `level` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add level", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `progress` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add progress", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `keys_bal` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add keys_bal", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `keys_total` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add keys_total", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `gain_level` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add gain_level", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `keys_today` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add keys_today", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `day_stamp` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add day_stamp", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `tasks` VARCHAR(255) NOT NULL DEFAULT ''", false);
EventDacha_DbCheck("add tasks", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `claimed_lvl` INT NOT NULL DEFAULT -1", false);
EventDacha_DbCheck("add claimed_lvl", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` ADD COLUMN `updated_at` INT NOT NULL DEFAULT 0", false);
EventDacha_DbCheck("add updated_at", 1060);
mysql_query(mysql, "ALTER TABLE `holiday_event_players` MODIFY `tasks` VARCHAR(255) NOT NULL DEFAULT ''", false);
EventDacha_DbCheck("modify tasks");
mysql_query(mysql, "CREATE INDEX `idx_keys_total` ON `holiday_event_players` (`keys_total`)", false);
EventDacha_DbCheck("index keys_total", 1061);

mysql_query(mysql, "SELECT `account_id`,`level`,`progress`,`keys_bal`,`keys_total`,`gain_level`,`keys_today`,`day_stamp`,`tasks`,`claimed_lvl` FROM `holiday_event_players` LIMIT 1", false);
new err = EventDacha_DbCheck("verify");
printf("[Event][DB] schema %s", err == 0 ? "OK" : "BROKEN");
return err == 0 ? 1 : 0;
}

stock EventDacha_TodayStamp()
{
new y,m,d;
getdate(y,m,d);
return y*10000 + m*100 + d;
}

stock EventDacha_ResetPlayer(playerid)
{
g_Holiday[playerid][heLoaded] = false;
g_HolidayPendingOpen[playerid] = false;
g_Holiday[playerid][heLevel] = 0;
g_Holiday[playerid][heProgress] = 0;
g_Holiday[playerid][heKeys] = 0;
g_Holiday[playerid][heKeysTotal] = 0;
g_Holiday[playerid][heGainLevel] = 0;
g_Holiday[playerid][heKeysEarnedToday] = 0;
g_Holiday[playerid][hePremium] = 0;
g_Holiday[playerid][heScreen] = HE_SCR_MAIN;
g_Holiday[playerid][heRewardClaimed] = false;
g_Holiday[playerid][heClaimedLvl] = 0;
for(new i; i <= HE_TASKS_MAX; i++)
{
g_Holiday[playerid][heTaskProg][i] = 0;
g_Holiday[playerid][heTaskDone][i] = 0;
}
return 1;
}

stock EventDacha_Normalize(playerid)
{
new lvl = g_Holiday[playerid][heLevel];
if(lvl < 0) lvl = 0;
while(lvl < HOLIDAY_MAX_REWARD_LEVEL && g_Holiday[playerid][heProgress] >= g_HeLevelCost[lvl + 1])
{
g_Holiday[playerid][heProgress] -= g_HeLevelCost[lvl + 1];
lvl++;
}
g_Holiday[playerid][heLevel] = lvl;
if(g_Holiday[playerid][heClaimedLvl] > lvl) g_Holiday[playerid][heClaimedLvl] = lvl;
if(g_Holiday[playerid][heClaimedLvl] < 0) g_Holiday[playerid][heClaimedLvl] = 0;
return lvl;
}

forward EventDacha_OnLoad(playerid);
public EventDacha_OnLoad(playerid)
{
if(!IsPlayerConnected(playerid)) return 0;
if(g_Holiday[playerid][heLoaded]) return 1;

new rows = cache_get_row_count(mysql);
if(rows > 0)
	EventDacha_ApplyCacheRow(playerid);
else
{
	new query[256];
	mysql_format(mysql, query, sizeof(query),
		"INSERT INTO `holiday_event_players` (`account_id`,`day_stamp`,`claimed_lvl`,`updated_at`) VALUES (%d,%d,0,UNIX_TIMESTAMP())",
		GetPlayerAccountID(playerid), EventDacha_TodayStamp());
	mysql_query(mysql, query, false);
}
EventDacha_FinalizeLoad(playerid);
if(g_HolidayPendingOpen[playerid])
{
	g_HolidayPendingOpen[playerid] = false;
	EventDacha_SendMainPacket(playerid);
}
return 1;
}

stock EventDacha_ParseTasks(playerid, const str[])
{
new tmp[256];
format(tmp, sizeof(tmp), "%s", str);
new piece[32], idx;
while(tmp[0] && idx < 20)
{
new pos = strfind(tmp, ",");
if(pos == -1)
{
format(piece, sizeof(piece), "%s", tmp);
tmp[0] = 0;
}
else
{
strmid(piece, tmp, 0, pos);
format(tmp, sizeof(tmp), "%s", tmp[pos+1]);
}
new tid, prog, done;
if(sscanf(piece, "p<:>iii", tid, prog, done) == 0 && tid >= 1 && tid <= HE_TASKS_MAX)
{
g_Holiday[playerid][heTaskProg][tid] = prog;
g_Holiday[playerid][heTaskDone][tid] = done;
}
idx++;
}
return 1;
}

stock EventDacha_BuildTasksStr(playerid, dest[], len)
{
dest[0] = 0;
new part[24];
for(new i = 1; i <= HE_TASKS_MAX; i++)
{
format(part, sizeof(part), "%s%d:%d:%d",
dest[0] ? "," : "",
i,
g_Holiday[playerid][heTaskProg][i],
g_Holiday[playerid][heTaskDone][i]);
strcat(dest, part, len);
}
return 1;
}

stock EventDacha_ApplyCacheRow(playerid)
{
g_Holiday[playerid][heLevel] = cache_get_field_content_int(0, "level", mysql);
g_Holiday[playerid][heProgress] = cache_get_field_content_int(0, "progress", mysql);
g_Holiday[playerid][heKeys] = cache_get_field_content_int(0, "keys_bal", mysql);
g_Holiday[playerid][heKeysTotal] = cache_get_field_content_int(0, "keys_total", mysql);
g_Holiday[playerid][heGainLevel] = cache_get_field_content_int(0, "gain_level", mysql);
g_Holiday[playerid][heKeysEarnedToday] = cache_get_field_content_int(0, "keys_today", mysql);
g_Holiday[playerid][heClaimedLvl] = cache_get_field_content_int(0, "claimed_lvl", mysql);
if(g_Holiday[playerid][heClaimedLvl] < 0)
g_Holiday[playerid][heClaimedLvl] = g_Holiday[playerid][heLevel];
new day_stamp = cache_get_field_content_int(0, "day_stamp", mysql);
if(day_stamp != EventDacha_TodayStamp())
{
g_Holiday[playerid][heKeysEarnedToday] = 0;
for(new i = 1; i <= HE_TASKS_MAX; i++)
{
if(g_HeTaskType[i] == 2)
{
g_Holiday[playerid][heTaskProg][i] = 0;
g_Holiday[playerid][heTaskDone][i] = 0;
}
}
}
new tasks_str[256];
cache_get_field_content(0, "tasks", tasks_str, mysql, sizeof(tasks_str));
EventDacha_ParseTasks(playerid, tasks_str);
return 1;
}

stock EventDacha_FinalizeLoad(playerid)
{
if(g_Holiday[playerid][heLevel] < 0) g_Holiday[playerid][heLevel] = 0;
if(g_Holiday[playerid][heLevel] > HOLIDAY_MAX_REWARD_LEVEL) g_Holiday[playerid][heLevel] = HOLIDAY_MAX_REWARD_LEVEL;
EventDacha_Normalize(playerid);
if(g_Holiday[playerid][heGainLevel] < 0) g_Holiday[playerid][heGainLevel] = 0;
if(g_Holiday[playerid][heGainLevel] > HOLIDAY_MAX_GAIN_LEVEL) g_Holiday[playerid][heGainLevel] = HOLIDAY_MAX_GAIN_LEVEL;
g_Holiday[playerid][heLoaded] = true;
printf("[Event] Loaded pid=%d d=%d do=%d a=%d claimed=%d",
playerid, g_Holiday[playerid][heLevel], g_Holiday[playerid][heProgress],
g_Holiday[playerid][heGainLevel], g_Holiday[playerid][heClaimedLvl]);
return 1;
}

stock EventDacha_LoadPlayerSync(playerid)
{
if(g_Holiday[playerid][heLoaded]) return 1;
if(!IsPlayerConnected(playerid)) return 0;
EventDacha_Init();
if(!g_EventTablesReady)
g_EventTablesReady = (EventDacha_CreateTables() != 0);

new account_id = GetPlayerAccountID(playerid);
if(account_id <= 0) return 0;

new query[320];
mysql_format(mysql, query, sizeof(query),
	"SELECT `level`,`progress`,`keys_bal`,`keys_total`,`gain_level`,`keys_today`,`day_stamp`,`tasks`,`claimed_lvl` FROM `holiday_event_players` WHERE `account_id`=%d LIMIT 1",
	account_id);
mysql_query(mysql, query);
if(mysql_errno(mysql) != 0)
	printf("[Event][DB] load FAILED errno=%d acc=%d", mysql_errno(mysql), account_id);

if(cache_get_row_count(mysql) > 0)
	EventDacha_ApplyCacheRow(playerid);
else
{
	mysql_format(mysql, query, sizeof(query),
		"INSERT INTO `holiday_event_players` (`account_id`,`day_stamp`,`claimed_lvl`,`updated_at`) VALUES (%d,%d,0,UNIX_TIMESTAMP())",
		account_id, EventDacha_TodayStamp());
	mysql_query(mysql, query, false);
}
EventDacha_FinalizeLoad(playerid);
return 1;
}

stock EventDacha_LoadPlayer(playerid)
{
return EventDacha_LoadPlayerSync(playerid);
}

stock EventDacha_SavePlayer(playerid)
{
if(!IsPlayerConnected(playerid)) return 0;
new acc = GetPlayerAccountID(playerid);
if(acc <= 0) return 0;

g_Holiday[playerid][heLoaded] = true;

if(!g_EventTablesReady)
	g_EventTablesReady = (EventDacha_CreateTables() != 0);

new tasks_str[256];
EventDacha_BuildTasksStr(playerid, tasks_str, sizeof(tasks_str));

new query[1024];
mysql_format(mysql, query, sizeof(query),
	"INSERT INTO `holiday_event_players` \
	(`account_id`,`level`,`progress`,`keys_bal`,`keys_total`,`gain_level`,`keys_today`,`day_stamp`,`tasks`,`claimed_lvl`,`updated_at`) \
	VALUES (%d,%d,%d,%d,%d,%d,%d,%d,'%e',%d,UNIX_TIMESTAMP()) \
	ON DUPLICATE KEY UPDATE \
	`level`=VALUES(`level`),`progress`=VALUES(`progress`),`keys_bal`=VALUES(`keys_bal`),\
	`keys_total`=VALUES(`keys_total`),`gain_level`=VALUES(`gain_level`),`keys_today`=VALUES(`keys_today`),\
	`day_stamp`=VALUES(`day_stamp`),`tasks`=VALUES(`tasks`),`claimed_lvl`=VALUES(`claimed_lvl`),`updated_at`=UNIX_TIMESTAMP()",
	acc,
	g_Holiday[playerid][heLevel],
	g_Holiday[playerid][heProgress],
	g_Holiday[playerid][heKeys],
	g_Holiday[playerid][heKeysTotal],
	g_Holiday[playerid][heGainLevel],
	g_Holiday[playerid][heKeysEarnedToday],
	EventDacha_TodayStamp(),
	tasks_str,
	g_Holiday[playerid][heClaimedLvl]);

mysql_query(mysql, query, false);
new err = EventDacha_DbCheck("save");
if(err != 0)
{
	g_EventTablesReady = (EventDacha_CreateTables() != 0);
	if(g_EventTablesReady)
	{
		mysql_query(mysql, query, false);
		err = EventDacha_DbCheck("save retry");
	}
}
printf("[Event] SAVE pid=%d acc=%d a=%d lc=%d do=%d d=%d total=%d errno=%d",
	playerid, acc,
	g_Holiday[playerid][heGainLevel],
	g_Holiday[playerid][heKeys],
	g_Holiday[playerid][heProgress],
	g_Holiday[playerid][heLevel],
	g_Holiday[playerid][heKeysTotal],
	err);
return err == 0 ? 1 : 0;
}

stock EventDacha_NextCost(playerid)
{
new lvl = g_Holiday[playerid][heLevel];
if(lvl >= HOLIDAY_MAX_REWARD_LEVEL) return 0;
return g_HeLevelCost[lvl + 1];
}

stock EventDacha_CanClaim(playerid)
{
return (g_Holiday[playerid][heClaimedLvl] < g_Holiday[playerid][heLevel]) ? 1 : 0;
}

stock EventDacha_DailyLimit(playerid)
{
new g = g_Holiday[playerid][heGainLevel];
if(g < 0) g = 0;
if(g > HOLIDAY_MAX_GAIN_LEVEL) g = HOLIDAY_MAX_GAIN_LEVEL;
new limit = g_HeGainLimit[g];
if(g_Holiday[playerid][hePremium])
limit += HOLIDAY_BP_LIMIT_BONUS;
return limit;
}

stock EventDacha_GetBC(playerid)
{
return GetPlayerDonateRub(playerid);
}

stock EventDacha_TakeBC(playerid, amount)
{
if(amount <= 0) return 0;
if(GetPlayerDonateRub(playerid) < amount) return 0;
GivePlayerDonateRub(playerid, -amount, "Winter event", true, true);
return 1;
}

stock EventDacha_GiveBC(playerid, amount)
{
if(amount <= 0) return 0;
GivePlayerDonateRub(playerid, amount, "Winter event", true, true);
return 1;
}

stock EventDacha_TakeMoney(playerid, amount)
{
if(amount <= 0) return 1;
if(GetPlayerData(playerid, P_MONEY) < amount) return 0;
#if defined GivePlayerMoneyEx
GivePlayerMoneyEx(playerid, -amount, "Event NY", true, true);
#else
AddPlayerData(playerid, P_MONEY, -, amount);
#endif
return 1;
}

stock EventDacha_GiveMoney(playerid, amount)
{
if(amount <= 0) return 0;
#if defined GivePlayerMoneyEx
GivePlayerMoneyEx(playerid, amount, "Event NY reward", true, true);
#else
AddPlayerData(playerid, P_MONEY, +, amount);
#endif
return 1;
}

stock EventDacha_Notify(playerid, const msg[])
{
new caption[144], btn[8];
format(caption, sizeof(caption), "%s", msg);
format(btn, sizeof(btn), "OK");
#if defined ShowNotificationSile
ShowNotificationSile(playerid, 2, 5, 0, 0, caption, btn);
#else
SendClientMessage(playerid, -1, caption);
#endif
return 1;
}

stock EventDacha_AddKeys(playerid, amount, bool:fromMinigame = false)
{
if(!IsPlayerConnected(playerid) || amount <= 0) return 0;
g_Holiday[playerid][heLoaded] = true;

if(fromMinigame)
{
	new left = EventDacha_DailyLimit(playerid) - g_Holiday[playerid][heKeysEarnedToday];
	if(left <= 0)
	{
		EventDacha_Notify(playerid, "Дневной лимит звёзд с мини-игр исчерпан");
		return 0;
	}
	if(amount > left) amount = left;
	g_Holiday[playerid][heKeysEarnedToday] += amount;
}

EventDacha_GiveStars(playerid, amount);
EventDacha_TaskProgress(playerid, 5, amount);
EventDacha_SavePlayer(playerid);
printf("[Event] AddKeys pid=%d +%d lc=%d", playerid, amount, g_Holiday[playerid][heKeys]);
return amount;
}

stock EventDacha_InvestKeys(playerid, amount)
{
if(!g_Holiday[playerid][heLoaded] || amount <= 0) return 0;
if(g_Holiday[playerid][heKeys] < amount) amount = g_Holiday[playerid][heKeys];
if(amount <= 0) return 0;

new need = EventDacha_NextCost(playerid);
if(need <= 0) return 0;

new room = need - g_Holiday[playerid][heProgress];
if(room <= 0) return 0;
if(amount > room) amount = room;

g_Holiday[playerid][heKeys] -= amount;
g_Holiday[playerid][heProgress] += amount;
g_Holiday[playerid][heRewardClaimed] = false;
EventDacha_SavePlayer(playerid);
return amount;
}

stock EventDacha_TaskProgress(playerid, taskid, add)
{
if(taskid < 1 || taskid > HE_TASKS_MAX) return 0;
if(add <= 0) return 0;
if(g_Holiday[playerid][heTaskDone][taskid]) return 0;

g_Holiday[playerid][heTaskProg][taskid] += add;
if(g_Holiday[playerid][heTaskProg][taskid] >= g_HeTaskNeed[taskid])
{
	g_Holiday[playerid][heTaskProg][taskid] = g_HeTaskNeed[taskid];
	g_Holiday[playerid][heTaskDone][taskid] = 1;
	EventDacha_Notify(playerid, "Задание выполнено");
	EventDacha_SavePlayer(playerid);
	EventDacha_Update(playerid, 1);
	if(g_Holiday[playerid][heScreen] == HE_SCR_TASKS)
		EventDacha_ActionScreen(playerid, HE_SCR_TASKS, 0);
}
return 1;
}

stock EventDacha_TaskSet(playerid, taskid, value)
{
if(taskid < 1 || taskid > HE_TASKS_MAX) return 0;
new diff = value - g_Holiday[playerid][heTaskProg][taskid];
if(diff <= 0) return 0;
return EventDacha_TaskProgress(playerid, taskid, diff);
}

stock EventDacha_InitWorld()
{
if(g_EventWorldInited) return 1;
g_EventWorldInited = true;

#if defined CreateDynamicActor
	g_HeHubActor = CreateDynamicActor(250, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2], g_HeHubPos[3]);
#else
	g_HeHubActor = CreateActor(250, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2], g_HeHubPos[3]);
#endif

#if defined CreateDynamic3DTextLabel
	g_HeHubLabel = CreateDynamic3DTextLabel(
		"{FFFF00}Полярник Клаус\n{FFFFFF}Подойдите для {FFFF00}взаимодействия",
		0xFFFFFFFF, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2] + 1.0, 12.0);
	g_HeHubPickup = CreateDynamicPickup(1239, 1, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2]);
#else
	g_HeHubLabel = Create3DTextLabel(
		"{FFFF00}Полярник Клаус\n{FFFFFF}Подойдите для взаимодействия",
		0xFFFFFFFF, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2] + 1.0, 12.0, 0, 0);
	g_HeHubPickup = CreatePickup(1239, 1, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2]);
#endif

for(new i; i < HE_SPAWN_NPC_COUNT; i++)
{
	#if defined CreateDynamicActor
		g_HeSpawnActor[i] = CreateDynamicActor(192, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2], g_HeSpawnPos[i][3]);
	#else
		g_HeSpawnActor[i] = CreateActor(192, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2], g_HeSpawnPos[i][3]);
	#endif

	#if defined CreateDynamic3DTextLabel
		g_HeSpawnLabel[i] = CreateDynamic3DTextLabel(
			"Событие - {FFFF00}Новогоднее чудо\n{FFFFFF}Подойдите для {FFFF00}взаимодействия",
			0xFFFFFFFF, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2] + 1.0, 12.0);
		g_HeSpawnPickup[i] = CreateDynamicPickup(1239, 1, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2]);
	#else
		g_HeSpawnLabel[i] = Create3DTextLabel(
			"Событие - {FFFF00}Новогоднее чудо\n{FFFFFF}Подойдите для взаимодействия",
			0xFFFFFFFF, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2] + 1.0, 12.0, 0, 0);
		g_HeSpawnPickup[i] = CreatePickup(1239, 1, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2]);
	#endif
}

printf("[Event] World NPCs inited (hub + %d spawn)", HE_SPAWN_NPC_COUNT);
return 1;
}

stock EventDacha_IsNearHub(playerid, Float:range = 3.0)
{
return IsPlayerInRangeOfPoint(playerid, range, g_HeHubPos[0], g_HeHubPos[1], g_HeHubPos[2]);
}

stock EventDacha_IsNearSpawnNpc(playerid, Float:range = 3.0)
{
for(new i; i < HE_SPAWN_NPC_COUNT; i++)
{
if(IsPlayerInRangeOfPoint(playerid, range, g_HeSpawnPos[i][0], g_HeSpawnPos[i][1], g_HeSpawnPos[i][2]))
return i;
}
return -1;
}

stock EventDacha_TryInteract(playerid)
{
if(EventDacha_IsNearHub(playerid) || EventDacha_IsNearSpawnNpc(playerid) != -1)
{
EventDacha_SendMainPacket(playerid);
return 1;
}
return 0;
}

stock EventDacha_GiveStars(playerid, amount)
{
if(amount <= 0) return 0;
new levelBefore = g_Holiday[playerid][heLevel];
g_Holiday[playerid][heProgress] += amount;
g_Holiday[playerid][heKeysTotal] += amount;
EventDacha_Normalize(playerid);
if(g_Holiday[playerid][heLevel] > levelBefore)
EventDacha_Notify(playerid, "Открылся новый уровень в ивенте");
return amount;
}

stock EventDacha_BuildTasksJson(playerid, dest[], len)
{
dest[0] = '[';
dest[1] = EOS;
new part[64], first = 1;
for(new i = 1; i <= HE_TASKS_MAX; i++)
{
new done = g_Holiday[playerid][heTaskDone][i];
if(done >= 2) continue;
format(part, sizeof(part), "%s{\"id\":%d,\"p\":%d,\"s\":%d}",
first ? "" : ",",
i,
g_Holiday[playerid][heTaskProg][i],
done == 1 ? 1 : 4);
strcat(dest, part, len);
first = 0;
}
strcat(dest, "]", len);
return 1;
}

stock EventDacha_AttachTasks(playerid, Node:json)
{
#pragma unused playerid, json
return 1;
}

stock EventDacha_BuildMainJson(playerid, Node:json, screen = -1)
{
#pragma unused playerid, json, screen
return 1;
}

stock EventDacha_SendMainPacket(playerid)
{
if(!IsPlayerConnected(playerid)) return 0;

if(!g_EventTablesReady)
	g_EventTablesReady = (EventDacha_CreateTables() != 0);

if(!g_Holiday[playerid][heLoaded])
	EventDacha_LoadPlayerSync(playerid);

g_HolidayPendingOpen[playerid] = false;
g_Holiday[playerid][heScreen] = HE_SCR_MAIN;
EventDacha_Normalize(playerid);

new tk[640];
EventDacha_BuildTasksJson(playerid, tk, sizeof(tk));

new raw[1200];
format(raw, sizeof(raw),
	"{\"page\":1,\"d\":%d,\"a\":%d,\"do\":%d,\"lc\":%d,\"bc\":%d,\"p\":%d,\"l\":1,\"ln\":%d,\"la\":0,\"tka\":0,\"tk\":%s}",
	g_Holiday[playerid][heLevel],
	g_Holiday[playerid][heGainLevel],
	g_Holiday[playerid][heProgress],
	g_Holiday[playerid][heProgress],
	EventDacha_GetBC(playerid),
	g_Holiday[playerid][hePremium] ? 1 : 0,
	EventDacha_CanClaim(playerid),
	tk);

new Node:json;
if(JSON_Parse(raw, json) != 0)
{
	printf("[Event] OPEN PARSE FAIL pid=%d", playerid);
	return 0;
}
printf("[Event] OPEN pid=%d d=%d a=%d do=%d ln=%d", playerid,
	g_Holiday[playerid][heLevel], g_Holiday[playerid][heGainLevel],
	g_Holiday[playerid][heProgress], EventDacha_CanClaim(playerid));

ShowPlayerGUI(playerid, 30, json);
JSON_Cleanup(json);
return 1;
}

stock EventDacha_Open(playerid)
{
return EventDacha_SendMainPacket(playerid);
}

stock EventDacha_Update(playerid, type = 1, screen = -1)
{
if(!IsPlayerConnected(playerid)) return 0;
EventDacha_Normalize(playerid);
if(screen < 0) screen = g_Holiday[playerid][heScreen];
if(screen < HE_SCR_MAIN || screen > HE_SCR_GAMES) screen = HE_SCR_MAIN;

new gain = g_Holiday[playerid][heGainLevel];
new lvl = g_Holiday[playerid][heLevel];
new prog = g_Holiday[playerid][heProgress];
new bc = EventDacha_GetBC(playerid);
new claimed = EventDacha_CanClaim(playerid);
new send_t = type;
if(send_t == 2 && gain <= 0) send_t = 1;

new tk[640];
EventDacha_BuildTasksJson(playerid, tk, sizeof(tk));

new raw[1200];
format(raw, sizeof(raw),
	"{\"t\":%d,\"a\":%d,\"d\":%d,\"do\":%d,\"lc\":%d,\"bc\":%d,\"ln\":%d,\"p\":%d,\"l\":%d,\"la\":0,\"tka\":0,\"tk\":%s}",
	send_t, gain, lvl, prog, prog, bc, claimed,
	g_Holiday[playerid][hePremium] ? 1 : 0, screen, tk);

new Node:json;
if(JSON_Parse(raw, json) != 0)
{
	printf("[Event] Update PARSE FAIL pid=%d", playerid);
	return 0;
}
OnPacketIncoming(playerid, 30, json);
JSON_Cleanup(json);
printf("[Event] Update pid=%d t=%d a=%d d=%d do=%d", playerid, send_t, gain, lvl, prog);
return 1;
}

stock EventDacha_GiveLevelReward(playerid, levelId)
{
if(levelId < 1 || levelId > HOLIDAY_MAX_REWARD_LEVEL) return 0;
if(GetPlayerAccountID(playerid) <= 0) return 0;

new itemid = HOLIDAY_REWARD_ITEM_BASE + levelId;
if(!AddPlayerCaseReward(playerid, HOLIDAY_REWARD_CASE_ID, itemid, false))
{
	printf("[Event] /reward queue FAILED pid=%d lvl=%d item=%d", playerid, levelId, itemid);
	return 0;
}
printf("[Event] /reward queued pid=%d lvl=%d item=%d type=%d", playerid, levelId, itemid, g_HeLevelType[levelId]);
return 1;
}

stock EventDacha_ActionGainUpgrade(playerid)
{
EventDacha_Init();
g_Holiday[playerid][heLoaded] = true;

new g = g_Holiday[playerid][heGainLevel];
if(g < 0) g = 0;
if(g >= HOLIDAY_MAX_GAIN_LEVEL)
{
	EventDacha_Notify(playerid, "Usilenie max");
	return EventDacha_SendMainPacket(playerid);
}

new next = g + 1;
new cost = g_HeGainCost[next];
if(cost <= 0) cost = 1000;

printf("[Event] GAIN try pid=%d cur=%d next=%d cost=%d gift=%d money=%d",
	playerid, g, next, cost, g_HeGainGift[next], GetPlayerData(playerid, P_MONEY));

if(!EventDacha_TakeMoney(playerid, cost))
{
	EventDacha_Notify(playerid, "Nedostatochno deneg");
	return EventDacha_SendMainPacket(playerid);
}

g_Holiday[playerid][heGainLevel] = next;

new gift = g_HeGainGift[next];
if(gift < 0) gift = 0;
EventDacha_GiveStars(playerid, gift);

EventDacha_SavePlayer(playerid);

new msg[144];
format(msg, sizeof(msg), "Вы потратили %d рублей", cost);
EventDacha_Notify(playerid, msg);

printf("[Event] GAIN OK pid=%d a=%d lc=%d gift=%d",
	playerid, g_Holiday[playerid][heGainLevel], g_Holiday[playerid][heKeys], gift);

return EventDacha_Update(playerid, 2);
}

stock EventDacha_ActionBuyKeys(playerid, value)
{
new keys = value;
new cost = HOLIDAY_OFFER_COST_BC;
keys = HOLIDAY_OFFER_VALUE_KEYS;

if(keys != HOLIDAY_OFFER_VALUE_KEYS)
{
	cost = (keys * HOLIDAY_OFFER_COST_BC + HOLIDAY_OFFER_VALUE_KEYS - 1) / HOLIDAY_OFFER_VALUE_KEYS;
	if(cost < 1) cost = 1;
}

if(!EventDacha_TakeBC(playerid, cost))
{
	EventDacha_Notify(playerid, "Недостаточно BC");
	return EventDacha_Update(playerid, 1);
}


EventDacha_GiveStars(playerid, keys);
EventDacha_SavePlayer(playerid);

new msg[64];
format(msg, sizeof(msg), "+%d праздничных звёзд", keys);
EventDacha_Notify(playerid, msg);

return EventDacha_Update(playerid, 1);
}

stock EventDacha_SendClaimed(playerid)
{
new Node:json;
if(JSON_Parse("{\"t\":6,\"s\":1}", json) != 0) return 0;
OnPacketIncoming(playerid, 30, json);
JSON_Cleanup(json);
return 1;
}

stock EventDacha_ActionClaim(playerid)
{
EventDacha_Normalize(playerid);

new claimed = g_Holiday[playerid][heClaimedLvl];
new lvl = g_Holiday[playerid][heLevel];

if(claimed >= lvl)
{
	EventDacha_Notify(playerid, "Нет доступных наград");
	return EventDacha_Update(playerid, 1);
}

new given = 0;
for(new l = claimed + 1; l <= lvl; l++)
{
	if(!EventDacha_GiveLevelReward(playerid, l)) break;
	g_Holiday[playerid][heClaimedLvl] = l;
	given++;
}

if(given == 0)
{
	EventDacha_Notify(playerid, "Не удалось поместить награду в /reward");
	return EventDacha_Update(playerid, 1);
}

EventDacha_SavePlayer(playerid);
EventDacha_Notify(playerid, "Награда помещена в /reward");
EventDacha_SendClaimed(playerid);
return EventDacha_Update(playerid, 1);
}

#define HE_GAME_DUEL                (1)
#define HE_GAME_FROST               (2)
#define HE_MB_STARS_PLAY            (150)
#define HE_MB_STARS_WIN             (350)

new g_HeQueueLast = -2;

forward EventDacha_MBQueueTick();
forward EventDacha_AutoSave();
forward EventDacha_MBReward(playerid, result);
forward EventDacha_OnFrostBattleStart(playerid);
forward EventDacha_OnFrostBattleResult(playerid, result);

stock EventDacha_SendQueue(playerid, count)
{
new raw[64];
format(raw, sizeof(raw), "{\"t\":5,\"b\":%d,\"m\":%d}", HE_SCR_GAMES, count);
new Node:json;
if(JSON_Parse(raw, json) != 0) return 0;
OnPacketIncoming(playerid, 30, json);
JSON_Cleanup(json);
return 1;
}

stock EventDacha_MBBroadcastQueue()
{
g_HeQueueLast = MB_QueueCount();
if(MB_IsMatchRunning()) return 0;
for(new i; i < MAX_PLAYERS; i++)
{
if(!IsPlayerConnected(i) || !MB_IsQueued(i)) continue;
EventDacha_SendQueue(i, g_HeQueueLast);
}
return 1;
}

public EventDacha_MBQueueTick()
{
if(MB_QueueCount() != g_HeQueueLast)
EventDacha_MBBroadcastQueue();
return 1;
}

stock EventDacha_MBJoin(playerid)
{
if(MB_IsQueued(playerid))
{
EventDacha_SendQueue(playerid, MB_QueueCount());
return 1;
}
if(MB_IsMatchRunning())
return EventDacha_Notify(playerid, "Игра уже идёт, дождитесь её окончания");
if(MB_QueueCount() >= MB_MAX_PLAYERS)
return EventDacha_Notify(playerid, "Все места на игру заняты");
if(GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
return EventDacha_Notify(playerid, "Выйдите из транспорта, чтобы начать игру");

MB_Join(playerid);
EventDacha_MBBroadcastQueue();
return 1;
}

stock EventDacha_ActionCancelGame(playerid)
{
if(!MB_IsQueued(playerid))
{
EventDacha_SendQueue(playerid, -1);
return 1;
}
if(MB_IsPlayerInMatch(playerid)) return 1;

MB_Leave(playerid);
EventDacha_SendQueue(playerid, -1);
EventDacha_MBBroadcastQueue();
return 1;
}

public EventDacha_OnFrostBattleStart(playerid)
{
HidePlayerGUI(playerid, 30);
return 1;
}

public EventDacha_OnFrostBattleResult(playerid, result)
{
if(result < 0) return 1;
SetTimerEx("EventDacha_MBReward", 3500, false, "dd", playerid, result);
return 1;
}

public EventDacha_MBReward(playerid, result)
{
if(!IsPlayerConnected(playerid)) return 0;
EventDacha_LoadPlayer(playerid);

new levelBefore = g_Holiday[playerid][heLevel];
new want = HE_MB_STARS_PLAY + ((result == 1) ? HE_MB_STARS_WIN : 0);
new got = EventDacha_AddKeys(playerid, want, true);

EventDacha_TaskProgress(playerid, 4, 1);
EventDacha_TaskProgress(playerid, 7, 1);
EventDacha_TaskProgress(playerid, 8, 1);
if(result == 1)
	EventDacha_TaskProgress(playerid, 9, 1);

if(got > 0 && g_Holiday[playerid][heLevel] == levelBefore)
{
	new msg[96];
	format(msg, sizeof(msg), "Битва морозов: +%d праздничных звёзд", got);
	EventDacha_Notify(playerid, msg);
}
EventDacha_Update(playerid, 1);
return 1;
}

stock EventDacha_ActionPlayGame(playerid, gameid)
{
switch(gameid)
{
case HE_GAME_DUEL:
{
EventDacha_Notify(playerid, "Мороз Дуэлянт: в разработке");
}
case HE_GAME_FROST:
{
EventDacha_MBJoin(playerid);
}
default:
{
EventDacha_Notify(playerid, "Неизвестная мини-игра");
}
}
return 1;
}

stock EventDacha_ActionScreen(playerid, screen, id = 0)
{
#pragma unused id
if(screen < HE_SCR_MAIN || screen > HE_SCR_GAMES) screen = HE_SCR_MAIN;
g_Holiday[playerid][heScreen] = screen;
EventDacha_Normalize(playerid);

new tk[640];
EventDacha_BuildTasksJson(playerid, tk, sizeof(tk));

new raw[2600];
if(screen == HE_SCR_RATING)
{
	EventDacha_SavePlayer(playerid);
	new ratingJson[1800], place;
	EventDacha_BuildRating(playerid, ratingJson, sizeof(ratingJson), place);
	format(raw, sizeof(raw),
		"{\"t\":5,\"b\":%d,\"a\":%d,\"d\":%d,\"do\":%d,\"lc\":%d,\"bc\":%d,\"ln\":%d,\"p\":%d,\"l\":%d,\"la\":0,\"tka\":0,\"m\":%d,\"tk\":%s,\"j\":%s}",
		screen, g_Holiday[playerid][heGainLevel], g_Holiday[playerid][heLevel],
		g_Holiday[playerid][heProgress], g_Holiday[playerid][heProgress],
		EventDacha_GetBC(playerid), EventDacha_CanClaim(playerid),
		g_Holiday[playerid][hePremium] ? 1 : 0, screen,
		place, tk, ratingJson);
}
else if(screen == HE_SCR_GAMES && MB_IsQueued(playerid) && !MB_IsMatchRunning())
{
	format(raw, sizeof(raw),
		"{\"t\":5,\"b\":%d,\"a\":%d,\"d\":%d,\"do\":%d,\"lc\":%d,\"bc\":%d,\"ln\":%d,\"p\":%d,\"l\":%d,\"la\":0,\"tka\":0,\"m\":%d,\"tk\":%s}",
		screen, g_Holiday[playerid][heGainLevel], g_Holiday[playerid][heLevel],
		g_Holiday[playerid][heProgress], g_Holiday[playerid][heProgress],
		EventDacha_GetBC(playerid), EventDacha_CanClaim(playerid),
		g_Holiday[playerid][hePremium] ? 1 : 0, screen,
		MB_QueueCount(), tk);
}
else
{
	format(raw, sizeof(raw),
		"{\"t\":5,\"b\":%d,\"a\":%d,\"d\":%d,\"do\":%d,\"lc\":%d,\"bc\":%d,\"ln\":%d,\"p\":%d,\"l\":%d,\"la\":0,\"tka\":0,\"tk\":%s}",
		screen, g_Holiday[playerid][heGainLevel], g_Holiday[playerid][heLevel],
		g_Holiday[playerid][heProgress], g_Holiday[playerid][heProgress],
		EventDacha_GetBC(playerid), EventDacha_CanClaim(playerid),
		g_Holiday[playerid][hePremium] ? 1 : 0, screen, tk);
}

new Node:json;
if(JSON_Parse(raw, json) != 0)
{
	printf("[Event] Screen PARSE FAIL pid=%d b=%d", playerid, screen);
	return 0;
}
OnPacketIncoming(playerid, 30, json);
JSON_Cleanup(json);
return 1;
}

stock EventDacha_ActionTask(playerid, taskid)
{
if(taskid < 1 || taskid > HE_TASKS_MAX)
return EventDacha_ActionScreen(playerid, HE_SCR_TASKS);

new done = g_Holiday[playerid][heTaskDone][taskid];
if(done >= 2)
	return EventDacha_ActionScreen(playerid, HE_SCR_TASKS);

if(done == 1)
{
	new levelBefore = g_Holiday[playerid][heLevel];
	new award = g_HeTaskAward[taskid];
	g_Holiday[playerid][heTaskDone][taskid] = 2;
	EventDacha_GiveStars(playerid, award);
	EventDacha_SavePlayer(playerid);

	if(g_Holiday[playerid][heLevel] == levelBefore)
	{
		new msg[64];
		format(msg, sizeof(msg), "Получено: +%d праздничных звёзд", award);
		EventDacha_Notify(playerid, msg);
	}
	EventDacha_Update(playerid, 1);
	return EventDacha_ActionScreen(playerid, HE_SCR_TASKS);
}

switch(g_HeTaskBtn[taskid])
{
	case 5:
	{
		EventDacha_ActionScreen(playerid, HE_SCR_GAMES);
	}
	case 3:
	{
		HidePlayerGUI(playerid, 30);
		BlackPass_OpenTasksScreen(playerid);
	}
	case 2:
	{
		EventDacha_Notify(playerid, "Потратьте BC в донат-меню");
	}
	case 4:
	{
		EventDacha_Notify(playerid, "Откройте любые кейсы");
	}
	default:
	{
		EventDacha_Notify(playerid, "Выполните условие задания");
	}
}
return 1;
}

new g_HeRatingSaveTick;

stock EventDacha_BuildRating(playerid, dest[], len, &place)
{
dest[0] = '[';
dest[1] = EOS;
place = 0;

if(!g_EventTablesReady)
	g_EventTablesReady = (EventDacha_CreateTables() != 0);

if(GetTickCount() - g_HeRatingSaveTick > 5000)
{
	g_HeRatingSaveTick = GetTickCount();
	for(new i; i < MAX_PLAYERS; i++)
	{
		if(!IsPlayerConnected(i) || !g_Holiday[i][heLoaded]) continue;
		EventDacha_SavePlayer(i);
	}
}

new query[512];
mysql_format(mysql, query, sizeof(query),
	"SELECT a.name AS name, h.keys_total AS pts FROM holiday_event_players h INNER JOIN accounts a ON a.id=h.account_id WHERE h.keys_total > 0 ORDER BY h.keys_total DESC, a.name ASC LIMIT 20");

new Cache:ratingCache = mysql_query(mysql, query, true);
if(mysql_errno(mysql) != 0)
	printf("[Event][DB] rating FAILED errno=%d", mysql_errno(mysql));
new rows = cache_num_rows();
for(new row; row < rows; row++)
{
	new nick[MAX_PLAYER_NAME + 1], part[96];
	cache_get_field_content(row, "name", nick, sizeof(nick));
	format(part, sizeof(part), "%s{\"n\":\"%s\",\"och\":%d}",
		row ? "," : "", nick, cache_get_field_content_int(row, "pts"));
	strcat(dest, part, len);
}
cache_delete(ratingCache);
strcat(dest, "]", len);

new mine = g_Holiday[playerid][heKeysTotal];
if(mine > 0)
{
	mysql_format(mysql, query, sizeof(query),
		"SELECT COUNT(*) + 1 AS place_value FROM holiday_event_players WHERE keys_total > %d", mine);
	new Cache:placeCache = mysql_query(mysql, query, true);
	if(cache_num_rows())
		place = cache_get_field_content_int(0, "place_value");
	cache_delete(placeCache);
}
printf("[Event] RATING pid=%d rows=%d place=%d points=%d", playerid, rows, place, mine);
return 1;
}

stock EventDacha_OnBlackPassLevel(playerid, oldLevel, newLevel)
{
if(newLevel <= oldLevel) return 0;
EventDacha_LoadPlayer(playerid);
EventDacha_TaskSet(playerid, 1, (newLevel > 10) ? 10 : newLevel);
EventDacha_TaskProgress(playerid, 10, newLevel - oldLevel);
return 1;
}

stock EventDacha_OnBlackPassBought(playerid)
{
EventDacha_LoadPlayer(playerid);
return EventDacha_TaskProgress(playerid, 2, 1);
}

stock EventDacha_OnCaseOpened(playerid)
{
EventDacha_LoadPlayer(playerid);
return EventDacha_TaskProgress(playerid, 3, 1);
}

stock EventDacha_OnBCSpent(playerid, amount)
{
if(amount <= 0) return 0;
EventDacha_LoadPlayer(playerid);
return EventDacha_TaskProgress(playerid, 6, amount);
}

public EventDacha_AutoSave()
{
for(new i; i < MAX_PLAYERS; i++)
{
if(!IsPlayerConnected(i) || !g_Holiday[i][heLoaded]) continue;
EventDacha_SavePlayer(i);
}
return 1;
}

stock EventDacha_OnDisconnect(playerid)
{
if(g_Holiday[playerid][heLoaded])
EventDacha_SavePlayer(playerid);
EventDacha_ResetPlayer(playerid);
return 1;
}

stock EventDacha_HandlePacket(playerid, Node:json)
{
if(!IsPlayerConnected(playerid)) return 0;
EventDacha_Init();
EventDacha_LoadPlayer(playerid);

new c, t, b, e, id, s;
c = 0; t = -1; b = -1; e = 0; id = 0; s = 0;

JSON_GetInt(json, "c", c);
if(c == 1) return 1;

JSON_GetInt(json, "t", t);
JSON_GetInt(json, "b", b);
JSON_GetInt(json, "e", e);
JSON_GetInt(json, "id", id);
JSON_GetInt(json, "s", s);

printf("[Event] packet pid=%d t=%d b=%d e=%d id=%d s=%d", playerid, t, b, e, id, s);

switch(t)
{
	case HE_T_BUY_KEYS:
		return EventDacha_ActionBuyKeys(playerid, e);

	case HE_T_GAIN_UPGRADE:
		return EventDacha_ActionGainUpgrade(playerid);

	case HE_T_BP_OFFER:
	{
		EventDacha_Notify(playerid, "Black Pass Premium");
		return EventDacha_Update(playerid, 1);
	}

	case HE_T_SCREEN:
	{
		if(b == HE_SCR_TASKS)
		{
			if(id > 0)
				return EventDacha_ActionTask(playerid, id);
			return EventDacha_ActionScreen(playerid, HE_SCR_TASKS);
		}
		if(b == HE_SCR_GAMES)
		{
			if(id > 0)
				return EventDacha_ActionPlayGame(playerid, id);
			if(id < 0)
				return EventDacha_ActionCancelGame(playerid);
			return EventDacha_ActionScreen(playerid, HE_SCR_GAMES);
		}
		if(b == HE_SCR_RATING)
			return EventDacha_ActionScreen(playerid, HE_SCR_RATING);
		return EventDacha_ActionScreen(playerid, HE_SCR_MAIN);
	}

	case HE_T_CLAIM_REWARD:
		return EventDacha_ActionClaim(playerid);

	case HE_T_BUY_BC:
	{
		EventDacha_Notify(playerid, "Откройте донат-меню для покупки BC");
		return 1;
	}

	case HE_T_LAST_CHANCE:
	{
		EventDacha_Notify(playerid, "Последний шанс");
		return EventDacha_Update(playerid, 1);
	}
}
return EventDacha_Update(playerid, 1);
}

new bool:g_EventGamesReady;

stock EventDacha_Init()
{
if(!g_EventTablesReady)
g_EventTablesReady = (EventDacha_CreateTables() != 0);
if(!g_EventGamesReady)
{
g_EventGamesReady = true;
MB_Init();
EventDacha_InitWorld();
SetTimer("EventDacha_MBQueueTick", 2000, true);
SetTimer("EventDacha_AutoSave", 60000, true);
}
return 1;
}

CMD:eventt(playerid, params[])
{
#pragma unused params
return EventDacha_SendMainPacket(playerid);
}

CMD:elka(playerid, params[])
{
#pragma unused params
return EventDacha_SendMainPacket(playerid);
}

CMD:nytree(playerid, params[])
{
#pragma unused params
return EventDacha_SendMainPacket(playerid);
}


CMD:elkainvest(playerid, params[])
{
new amount;
if(sscanf(params, "d", amount) || amount <= 0)
amount = EventDacha_NextCost(playerid);
EventDacha_LoadPlayer(playerid);
EventDacha_InvestKeys(playerid, amount);
EventDacha_Update(playerid, 1);
return 1;
}

CMD:elkahelp(playerid, params[])
{
#pragma unused params
SendClientMessage(playerid, -1, "=== Новогоднее чудо ===");
SendClientMessage(playerid, -1, "/elka /eventt — открыть GUI ели");
SendClientMessage(playerid, -1, "NPC: Полярник Клаус (хаб) и точки на карте");
return 1;
}

forward EventDacha_TimerOpen(playerid);
public EventDacha_TimerOpen(playerid)
{
if(!IsPlayerConnected(playerid)) return 0;
return EventDacha_SendMainPacket(playerid);
}