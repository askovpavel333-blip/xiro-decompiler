/*
    ====================================================================
    НОВОГОДНИЙ МИР  |  Filterscript для SA-MP / CRMP (Pawn, 0.3.7+)
    ====================================================================
    Сюжет: кто-то крадёт подарки у игроков. 25 этапов, на каждом 8 жителей
    (NPC) рассказывают про Вора в чёрной маске. Поговори со всеми (клавиша Y
    рядом с NPC), ответь на тест — получишь приз. После 25 этапа Санта и
    Снегурочка проводят тебя до ёлки в личном измерении, прощаются и улетают
    на санях с оленями.

    Команды:  /ny      - начать / продолжить квест
              /nyexit  - выйти из квеста (прогресс сохраняется)
              /nyreset - сбросить свой прогресс (только RCON-админ)

    УСТАНОВКА:
      1) Создай папку  scriptfiles/NewYear/
      2) Скомпилируй, положи .amx в filterscripts/, добавь в server.cfg:
         filterscripts newyear_world
      3) Призы лежат в scriptfiles/NewYear/prizes.ini (создаётся сам).
         Формат строки:  этап=тип:значение[:патроны]
           1=money:5000
           5=score:1
           10=health:100
           15=armour:100
           20=weapon:24:100     (ID оружия : патроны)
           26=money:250000      (26 = приз за финал)
    Файл должен быть в кодировке Windows-1251 (для русских букв в Pawno).
    ====================================================================
*/


// ---------------------------------------------------------------- настройки
#define NY_STAGES       25
#define NY_NPCS         8
#define NY_VW           37000           // виртуальный мир игрока = NY_VW + playerid
#define NY_PRIZE_FILE   "NewYear/prizes.ini"

#define SKIN_SANTA      24              // тот же Дед Мороз, что в зимнем квесте мода
#define SKIN_SNEG       55              // <- поставь ID скина Снегурочки
#define MODEL_TREE      19076           // ёлка
#define MODEL_SLEIGH    19133           // <- ID модели саней/оленей (заглушка!)

// финальная сцена (личное измерение)
#define FIN_PX          833.0
#define FIN_PY          800.6
#define FIN_PZ          13.2
#define FIN_TX          841.0          // позиция ёлки
#define FIN_TY          800.6
#define FIN_TZ          13.2

// цвета диалогов (стиль Black Russia, красный заменён на жёлтый)
#define Y_      "{FFD700}"
#define W_      "{FFFFFF}"
#define G_      "{A9A9A9}"
#define C_YEL   0xFFD700FF

#define TD_P            8               // число текстдравов подсказки
#define TD_H            19              // число текстдравов панели

#define DLG_NY_TALK     7701
#define DLG_NY_QUIZ     7702
#define DLG_NY_INTRO    7703
#define DLG_NY_BYE      7704
#define DLG_NY_REPLY    7705
#define DLG_NY_ANSWER   7706
#define DLG_NY_WELCOME  7707

#define NY_PRESSED(%0) (((newkeys & (%0)) == (%0)) && ((oldkeys & (%0)) != (%0)))

// ---------------------------------------------------------------- данные
#define NY_SPOTS        8
#define NY_CAR_MODEL    28751
#define NY_CAR_DIST     4.0     // машина в 4 метрах от NPC

// x, y, z, угол (куда смотрит NPC - там же открытое место для машины)
new const Float:NY_Spot[NY_SPOTS][4] =
{
    {-422.930877, 1003.613037, 12.042777, 171.659759},
    {-940.224304, 2154.701660, 45.583961, 250.784454},
    {-1729.940185, 2080.486083, 9.550116, 82.587867},
    {-2165.839355, 1511.092773, 9.877460, 69.368743},
    {2130.156494, -1989.973022, 20.282188, 185.357925},
    {2235.683837, -1723.356933, 22.000938, 187.554992},
    {1945.048583, 2081.354248, 16.192081, 2.256011},
    {1758.838989, 2252.420898, 15.905587, 355.804809}
};

new const NY_SpotName[NY_SPOTS][] =
{
    "Технический центр",
    "Административное здание",
    "Нижегородский",
    "Площадь с подарками",
    "Крытая площадка с опорами",
    "Южный",
    "Подъезд с синей дверью",
    "Белое здание во дворе"
};

// порядок объезда (кратчайший круг), одинаковый на всех этапах
new const NY_Route[NY_STAGES][NY_NPCS] =
{
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4},
    {0, 3, 2, 1, 7, 6, 5, 4}
};

new ny_GpsTicks[MAX_PLAYERS];
new ny_Car[MAX_PLAYERS];

new const NY_Clue[NY_STAGES][] =
{
    "золотой обрывок ленты", "след от больших ботинок", "чёрную перчатку",
    "пустой мешок", "сломанный бант", "ключ от чужого дома",
    "мокрые следы у воды", "записку без подписи", "пуговицу от плаща",
    "чек из магазина игрушек", "рваный шарф", "детский рисунок с вором",
    "фонарик", "обёртку от конфеты", "открытку с отпечатком пальца",
    "монетку с гравировкой", "чёрную маску", "шапку-ушанку",
    "карту маршрута", "ящик с замком", "потерянный колокольчик",
    "угольный след", "билет на ночной поезд", "рацию",
    "связку украденных подарков"
};

new const NY_Hint[NY_STAGES][] =
{
    "Вор прошёл здесь ночью и утащил подарок у соседки.",
    "Вор заказал пиццу и сбежал, оставив пустой короб.",
    "Вор прятался за фонтаном и украл сумку с подарками.",
    "Вор проскочил мимо охраны под видом курьера.",
    "Вор менял краденые подарки на еду.",
    "Вор пытался улететь ночным рейсом.",
    "Вор прятал мешок под пирсом.",
    "Вор ушёл через парк, оставляя следы на снегу.",
    "Вор катался на льду, чтобы запутать след.",
    "Вор вынес подарки через служебный выход.",
    "Вор уехал первым автобусом, но вернулся.",
    "Вор украл подарки прямо с утренника.",
    "Вор пробрался в палаты к детям.",
    "Вор пытался открыть ячейку с чужими подарками.",
    "Вор спрятался на колокольне.",
    "Вор смотрел фильм, пока сообщник уносил мешки.",
    "Вор заправил машину и уехал на север.",
    "Вор прятал подарки среди ящиков.",
    "Вор бросил часть добычи под мостом.",
    "Вор притворялся продавцом на ярмарке.",
    "Вор отвлёк пожарных ложной тревогой.",
    "Вор оставил записку прямо в участке.",
    "Вор купил билет и никуда не поехал.",
    "Вор готовил здесь большой мешок.",
    "Вор пойман, а все подарки возвращены владельцам!"
};

new const NY_Name[NY_NPCS][] =
{
    "Тимофей (дворник)", "Зинаида (продавщица)", "Лёша (курьер)", "Марк (полицейский)",
    "Баба Нина", "Гоша (таксист)", "Оля (студентка)", "Дядя Вася (сторож)"
};

new const NY_Skin[NY_NPCS] = {60, 10, 12, 23, 29, 56, 98, 161};

// шаблоны реплик: %s = место, %s = что видели, %s = улика
new const NY_Tpl[NY_NPCS][] =
{
    "Ох, ну и ночка в районе «%s»! %s Рядом я нашёл %s, возьмите на заметку.",
    "Весь день шепчутся про вора. Я торгую у «%s» и видела: %s А ещё осталась %s.",
    "Развожу посылки, а у «%s» всё вверх дном! %s Под ногами валялась %s.",
    "Полиция уже в курсе, мы на «%s». По свидетельствам: %s Улика у нас одна: %s.",
    "Слушай, внучок, на «%s» я всё видела. %s Он обронил %s.",
    "Вожу людей весь вечер, а у «%s» такое творится! %s В машине пассажир забыл %s.",
    "Мы с подругами у «%s» ждали праздник. %s Мы нашли %s, это точно его.",
    "Я сторожу «%s» третью зиму. %s Вот, нашёл у забора %s."
};

new const NY_Reply[3][] =
{
    "Как выглядел вор?",
    "Куда он направился дальше?",
    "Я найду его и верну подарки!"
};

// ответ 1: внешность вора
new const NY_Ans0[NY_NPCS][] =
{
    "Высокий, весь в чёрном, лицо закрыто маской. Шёл тяжело, будто нёс мешок. Больше ничего не разглядел.",
    "Лица не видела, только чёрная маска. Зато мешок у него огромный, в таких подарки и таскают!",
    "Тень в капюшоне и маска до самых глаз. Бежал так быстро, что я даже окликнуть не успел.",
    "По описанию: мужчина крепкого телосложения, маска, чёрный плащ. Приметы сходятся с прошлыми кражами.",
    "Страшный такой, в маске. Я в молодости таких за версту чуяла, нехороший человек!",
    "Садился ко мне ночью: маска, перчатки и мешок. Ехать не стал, выскочил на светофоре.",
    "Мы видели силуэт в маске на крыше. Он бросил что-то вниз и исчез.",
    "Чёрная маска, тяжёлый мешок и шапка набекрень. Я погнался, да где мне, старику."
};

// ответ 2: куда ушёл (%s = следующее место)
new const NY_Ans1[NY_NPCS][] =
{
    "Кажется, побежал в сторону места «%s». Там и ищите.",
    "Слышала, как он бормотал про «%s». Наверное, туда и спрятался.",
    "Рация сказала: подозрительный тип у «%s». Поспешите!",
    "Ориентировка: вор замечен в районе «%s». Будьте осторожны.",
    "Мне ветер подсказал: «%s», милок. Иди, не стой.",
    "Он спрашивал дорогу до «%s». Я сказал, что не знаю, но, кажется, соврал.",
    "Мы слышали, как он говорил про «%s». Нам страшно, но вам он не страшен!",
    "След ведёт к «%s». Иди по следу, пока не замело."
};

// ответ 3: поддержка
new const NY_Ans2[NY_NPCS][] =
{
    "Вот это дело! Верни подарки, а я пока двор расчищу, чтобы тебе было легче идти.",
    "Золотой ты человек! Вся площадь будет за тебя болеть.",
    "Если поймаешь, доставлю подарки хозяевам бесплатно, за счёт заведения!",
    "Благодарю за гражданскую позицию. Улику сохрани, она пригодится.",
    "Ох, внучок, порадовал! Иди с Богом, а я за тебя помолюсь.",
    "Удачи тебе, дружище! Подвёз бы, да сегодня каждая минута на счету.",
    "Ура! Ты наш герой! Мы будем ждать тебя здесь с горячим чаем.",
    "Молодец! Вор от тебя далеко не уйдёт. Сторожи удачу, как я сторожу склад."
};

// ---------------------------------------------------------------- данные игроков
new bool:ny_Ui[MAX_PLAYERS];

// стартовые NPC квеста: x, y, z, угол
#define DLG_NY_NPC      7708
new const Float:NY_StartPos[][4] =
{
    {833.014587, 800.637329, 13.187586, 244.324981},
    {-2171.071533, 1566.683715, 9.883378, 265.918914},
    {1790.859619, 2527.861572, 14.554665, 204.590728},
    {-2436.902587, 187.530838, 26.133750, 347.160888},
    {2750.601806, -2439.601074, 21.813438, 83.556282}
};
new ny_StartArea[sizeof NY_StartPos];
new ny_AutoNpc[MAX_PLAYERS];
new ny_Stage[MAX_PLAYERS];
new ny_Actor[MAX_PLAYERS][NY_NPCS];
new Text3D:ny_Label[MAX_PLAYERS][NY_NPCS];
new ny_Talked[MAX_PLAYERS];
new ny_QuizOk[MAX_PLAYERS];
new bool:ny_InQuest[MAX_PLAYERS];
new bool:ny_Finale[MAX_PLAYERS];
new ny_Timer[MAX_PLAYERS];
new ny_Tree[MAX_PLAYERS];
new ny_Sleigh[MAX_PLAYERS];
new ny_FlyTicks[MAX_PLAYERS];
new Float:ny_Ret[MAX_PLAYERS][4];
new ny_RetInt[MAX_PLAYERS];
new ny_RetVW[MAX_PLAYERS];
new PlayerText:ny_Td[MAX_PLAYERS][8];     // всплывающая подсказка «Нажмите Y»
new ny_Pulse[MAX_PLAYERS];                // мигание клавиши Y
new bool:ny_PromptOn[MAX_PLAYERS];
new ny_PromptKey[MAX_PLAYERS];
new PlayerText:ny_Hud[MAX_PLAYERS][19];   // панель задания справа
new bool:ny_HudOn[MAX_PLAYERS];
new PlayerText:ny_Ban[MAX_PLAYERS][2];    // баннер этапа по центру
new ny_BanTimer[MAX_PLAYERS];
new ny_TalkNpc[MAX_PLAYERS];
new bool:ny_Busy[MAX_PLAYERS];            // открыт диалог разговора/теста

forward NY_Walk(playerid);
forward NY_Board(playerid);
forward NY_Fly(playerid);
forward NY_PromptTick();
forward NY_BannerHide(playerid);


// ---------------------------------------------------------------- сохранение
stock NY_Save(playerid)
{
    new n[MAX_PLAYER_NAME], p[96], s[16];
    GetPlayerName(playerid, n, sizeof n);
    format(p, sizeof p, "NewYear/save_%s.txt", n);
    new File:f = fopen(p, io_write);
    if (f)
    {
        format(s, sizeof s, "%d", ny_Stage[playerid]);
        fwrite(f, s);
        fclose(f);
    }
}

stock NY_Load(playerid)
{
    new n[MAX_PLAYER_NAME], p[96], s[16];
    ny_Stage[playerid] = 0;
    GetPlayerName(playerid, n, sizeof n);
    format(p, sizeof p, "NewYear/save_%s.txt", n);
    if (!fexist(p)) return 0;
    new File:f = fopen(p, io_read);
    if (f)
    {
        fread(f, s);
        fclose(f);
        ny_Stage[playerid] = strval(s);
    }
    return 1;
}

// ---------------------------------------------------------------- призы из файла
stock NY_CreateDefaultPrizes()
{
    new File:f = fopen(NY_PRIZE_FILE, io_write);
    if (!f)
    {
        print("[Новогодний Мир] Не могу создать prizes.ini: создай папку scriptfiles/NewYear/");
        return 0;
    }
    new s[64];
    fwrite(f, "; этап=тип:значение[:патроны]  (money, score, health, armour, weapon)\r\n");
    for (new i = 1; i <= NY_STAGES; i++)
    {
        if (i % 5 == 0) format(s, sizeof s, "%d=score:1\r\n", i);
        else format(s, sizeof s, "%d=money:%d\r\n", i, i * 2000);
        fwrite(f, s);
    }
    fwrite(f, "26=money:250000\r\n");
    fclose(f);
    return 1;
}

stock NY_Prize(playerid, stage)
{
    new File:f = fopen(NY_PRIZE_FILE, io_read);
    if (!f) return 0;
    new ny_line[96], msg[128];
    while (fread(f, ny_line))
    {
        new eq = strfind(ny_line, "=");
        if (eq == -1 || strval(ny_line) != stage) continue;
        new c1 = strfind(ny_line, ":", false, eq);
        if (c1 == -1) continue;
        new type[16];
        strmid(type, ny_line, eq + 1, c1, sizeof type);
        new val = strval(ny_line[c1 + 1]);
        new c2 = strfind(ny_line, ":", false, c1 + 1);
        new val2 = (c2 != -1) ? strval(ny_line[c2 + 1]) : 0;

        if (!strcmp(type, "money", true))
        {
            GivePlayerMoneyEx(playerid, val, "NewYear");
            format(msg, sizeof msg, "Приз: " Y_ "$%d", val);
        }
        else if (!strcmp(type, "score", true))
        {
            AddPlayerData(playerid, P_EXP, +, val);
            UpdatePlayerDatabaseInt(playerid, "exp", GetPlayerExp(playerid));
            format(msg, sizeof msg, "Приз: " Y_ "+%d EXP", val);
        }
        else if (!strcmp(type, "health", true))
        {
            SetPlayerHealthEx(playerid, float(val));
            format(msg, sizeof msg, "Приз: " Y_ "здоровье %d", val);
        }
        else if (!strcmp(type, "armour", true))
        {
            SetPlayerArmour(playerid, float(val));
            format(msg, sizeof msg, "Приз: " Y_ "броня %d", val);
        }
        else if (!strcmp(type, "weapon", true))
        {
            GivePlayerWeapon(playerid, val, val2);
            format(msg, sizeof msg, "Приз: " Y_ "оружие ID %d (%d патр.)", val, val2);
        }
        else break;
        SendClientMessage(playerid, -1, msg);
        break;
    }
    fclose(f);
    return 1;
}

// ---------------------------------------------------------------- вспомогательные текстдравы
stock PlayerText:NY_Spr(playerid, Float:x, Float:y, Float:w, Float:h, color)
{
    new PlayerText:t = CreatePlayerTextDraw(playerid, x, y, "LD_SPAC:white");
    PlayerTextDrawFont(playerid, t, 4);
    PlayerTextDrawTextSize(playerid, t, w, h);
    PlayerTextDrawColor(playerid, t, color);
    return t;
}

stock PlayerText:NY_Txt(playerid, Float:x, Float:y, str[], Float:lw, Float:lh, color, align = 1)
{
    new PlayerText:t = CreatePlayerTextDraw(playerid, x, y, str);
    PlayerTextDrawFont(playerid, t, 1);
    PlayerTextDrawLetterSize(playerid, t, lw, lh);
    PlayerTextDrawColor(playerid, t, color);
    PlayerTextDrawAlignment(playerid, t, align);
    PlayerTextDrawSetShadow(playerid, t, 0);
    PlayerTextDrawSetOutline(playerid, t, 0);
    return t;
}

// ---------------------------------------------------------------- подсказка снизу (как в Black Russia, в жёлтом стиле)
// Раскладка в координатах 640x480. Меняй числа ниже, чтобы подвинуть/увеличить.
stock NY_PromptCreate(playerid)
{
    ny_Td[playerid][0] = NY_Spr(playerid, 204.0, 387.0, 232.0, 44.0, 0xFFD70040);   // мягкая жёлтая рамка
    ny_Td[playerid][1] = NY_Spr(playerid, 205.0, 388.0, 230.0, 42.0, 0x14110AE8);   // тёмная панель
    ny_Td[playerid][2] = NY_Spr(playerid, 205.0, 428.0, 230.0, 2.0, 0xFFD700FF);    // жёлтая линия снизу
    ny_Td[playerid][3] = NY_Spr(playerid, 214.0, 396.0, 30.0, 30.0, 0xB8960AFF);    // тень клавиши (объём)
    ny_Td[playerid][4] = NY_Spr(playerid, 214.0, 394.0, 30.0, 29.0, 0xFFD700FF);    // клавиша Y
    ny_Td[playerid][5] = NY_Txt(playerid, 229.0, 396.0, "Y", 0.36, 1.8, 0x1A1500FF, 2);
    PlayerTextDrawFont(playerid, ny_Td[playerid][5], 2);
    ny_Td[playerid][6] = NY_Txt(playerid, 254.0, 393.0, "Нажмите, чтобы поговорить", 0.17, 0.9, 0xF0E4A8FF);
    ny_Td[playerid][7] = NY_Txt(playerid, 254.0, 405.0, "NPC", 0.26, 1.3, 0xFFD700FF);
    ny_PromptOn[playerid] = false;
}

stock NY_PromptDestroy(playerid)
{
    for (new i = 0; i < TD_P; i++) PlayerTextDrawDestroy(playerid, ny_Td[playerid][i]);
    ny_PromptOn[playerid] = false;
}

stock NY_PromptHide(playerid)
{
    if (!ny_PromptOn[playerid]) return 0;
    for (new i = 0; i < TD_P; i++) PlayerTextDrawHide(playerid, ny_Td[playerid][i]);
    ny_PromptOn[playerid] = false;
    ny_PromptKey[playerid] = -1;
    return 1;
}

stock NY_PromptShow(playerid, npc, bool:test)
{
    new key = npc + (test ? 100 : 0);
    if (ny_PromptOn[playerid] && ny_PromptKey[playerid] == key) return 0;
    if (test) PlayerTextDrawSetString(playerid, ny_Td[playerid][6], "Нажмите, чтобы пройти тест");
    else PlayerTextDrawSetString(playerid, ny_Td[playerid][6], "Нажмите, чтобы поговорить");
    PlayerTextDrawSetString(playerid, ny_Td[playerid][7], NY_Name[npc]);
    PlayerTextDrawColor(playerid, ny_Td[playerid][4], 0xFFD700FF);
    for (new i = 0; i < TD_P; i++) PlayerTextDrawShow(playerid, ny_Td[playerid][i]);
    ny_PromptOn[playerid] = true;
    ny_PromptKey[playerid] = key;
    ny_Pulse[playerid] = 0;
    return 1;
}

// лёгкое мигание клавиши Y, пока подсказка на экране
stock NY_PromptPulse(playerid)
{
    if (!ny_PromptOn[playerid]) return 0;
    ny_Pulse[playerid] ^= 1;
    PlayerTextDrawColor(playerid, ny_Td[playerid][4], ny_Pulse[playerid] ? 0xFFEB70FF : 0xFFD700FF);
    PlayerTextDrawShow(playerid, ny_Td[playerid][4]);
    PlayerTextDrawShow(playerid, ny_Td[playerid][5]);
    return 1;
}

stock NY_FindNpc(playerid)
{
    for (new i = 0; i < NY_NPCS; i++)
    {
        if (ny_Actor[playerid][i] == INVALID_ACTOR_ID) continue;
        new Float:x, Float:y, Float:z;
        GetActorPos(ny_Actor[playerid][i], x, y, z);
        if (IsPlayerInRangeOfPoint(playerid, 2.5, x, y, z)) return i;
    }
    return -1;
}

// ---------------------------------------------------------------- панель задания справа
// Раскладка в координатах 640x480: x=462..632, y=146..238.
stock NY_HudCreate(playerid)
{
    ny_Hud[playerid][0] = NY_Spr(playerid, 461.0, 145.0, 172.0, 94.0, 0xFFD70050);      // мягкая жёлтая рамка
    ny_Hud[playerid][1] = NY_Spr(playerid, 462.0, 146.0, 170.0, 92.0, 0x14110AE8);      // тёмная панель
    ny_Hud[playerid][2] = NY_Spr(playerid, 462.0, 146.0, 170.0, 16.0, 0xFFD700FF);      // жёлтая шапка
    ny_Hud[playerid][3] = NY_Txt(playerid, 469.0, 148.0, "НОВОГОДНИЙ МИР", 0.2, 1.0, 0x1A1500FF);
    ny_Hud[playerid][4] = NY_Txt(playerid, 626.0, 148.0, "1/25", 0.2, 1.0, 0x1A1500FF, 3);
    ny_Hud[playerid][5] = NY_Txt(playerid, 469.0, 167.0, "-", 0.23, 1.15, 0xFFFFFFFF);
    ny_Hud[playerid][6] = NY_Txt(playerid, 469.0, 184.0, "-", 0.16, 0.85, 0xF0E4A8FF);
    for (new i = 0; i < NY_NPCS; i++)
        ny_Hud[playerid][7 + i] = NY_Spr(playerid, 469.0 + i * 19.0, 198.0, 16.0, 7.0, 0xFFFFFF30);   // 8 меток жителей
    ny_Hud[playerid][15] = NY_Spr(playerid, 469.0, 214.0, 154.0, 4.0, 0xFFFFFF30);      // фон полосы прогресса
    ny_Hud[playerid][16] = NY_Spr(playerid, 469.0, 214.0, 1.0, 4.0, 0xFFD700FF);        // сама полоса
    ny_Hud[playerid][17] = NY_Txt(playerid, 626.0, 221.0, "0%", 0.14, 0.75, 0xFFD700FF, 3);
    ny_Hud[playerid][18] = NY_Txt(playerid, 469.0, 221.0, "Прогресс квеста", 0.14, 0.75, 0xA9A9A9FF);

    ny_Ban[playerid][0] = NY_Txt(playerid, 320.0, 120.0, "ЭТАП", 0.55, 2.4, 0xFFD700FF, 2);
    PlayerTextDrawSetOutline(playerid, ny_Ban[playerid][0], 2);
    PlayerTextDrawBackgroundColor(playerid, ny_Ban[playerid][0], 0x000000FF);
    ny_Ban[playerid][1] = NY_Txt(playerid, 320.0, 158.0, "-", 0.28, 1.4, 0xFFFFFFFF, 2);
    PlayerTextDrawSetOutline(playerid, ny_Ban[playerid][1], 1);
    PlayerTextDrawBackgroundColor(playerid, ny_Ban[playerid][1], 0x000000FF);
    ny_HudOn[playerid] = false;
}

stock NY_HudDestroy(playerid)
{
    for (new i = 0; i < TD_H; i++) PlayerTextDrawDestroy(playerid, ny_Hud[playerid][i]);
    for (new i = 0; i < 2; i++) PlayerTextDrawDestroy(playerid, ny_Ban[playerid][i]);
    ny_HudOn[playerid] = false;
}

stock NY_HudUpdate(playerid)
{
    new st = ny_Stage[playerid];
    if (st < 1 || st > NY_STAGES) return 0;
    new cnt = 0, str[96];
    for (new i = 0; i < NY_NPCS; i++) if (ny_Talked[playerid] & (1 << i)) cnt++;

    format(str, sizeof str, "%d/%d", st, NY_STAGES);
    PlayerTextDrawSetString(playerid, ny_Hud[playerid][4], str);
    PlayerTextDrawSetString(playerid, ny_Hud[playerid][5], NY_SpotName[NY_TargetSpot(playerid)]);
    if (cnt == NY_NPCS) format(str, sizeof str, "Пройдите тест у любого жителя");
    else format(str, sizeof str, "Поговорите с жителями: %d/%d", cnt, NY_NPCS);
    PlayerTextDrawSetString(playerid, ny_Hud[playerid][6], str);

    for (new i = 0; i < NY_NPCS; i++)
        PlayerTextDrawColor(playerid, ny_Hud[playerid][7 + i], (ny_Talked[playerid] & (1 << i)) ? 0xFFD700FF : 0xFFFFFF30);

    new Float:frac = (float(st - 1) + float(cnt) / float(NY_NPCS)) / float(NY_STAGES);
    new Float:w = 154.0 * frac;
    if (w < 1.0) w = 1.0;
    PlayerTextDrawTextSize(playerid, ny_Hud[playerid][16], w, 4.0);
    format(str, sizeof str, "%d%%", floatround(frac * 100.0, floatround_floor));
    PlayerTextDrawSetString(playerid, ny_Hud[playerid][17], str);

    if (ny_HudOn[playerid]) for (new i = 0; i < TD_H; i++) PlayerTextDrawShow(playerid, ny_Hud[playerid][i]);
    return 1;
}

stock NY_HudShow(playerid)
{
    ny_HudOn[playerid] = true;
    NY_HudUpdate(playerid);
    for (new i = 0; i < TD_H; i++) PlayerTextDrawShow(playerid, ny_Hud[playerid][i]);
}

stock NY_HudHide(playerid)
{
    if (!ny_HudOn[playerid]) return 0;
    for (new i = 0; i < TD_H; i++) PlayerTextDrawHide(playerid, ny_Hud[playerid][i]);
    ny_HudOn[playerid] = false;
    return 1;
}

public NY_BannerHide(playerid)
{
    ny_BanTimer[playerid] = 0;
    if (!IsPlayerConnected(playerid)) return 0;
    if (ny_Ui[playerid])
    {
        PlayerTextDrawHide(playerid, ny_Ban[playerid][0]);
        PlayerTextDrawHide(playerid, ny_Ban[playerid][1]);
    }
    return 1;
}

stock NY_Banner(playerid, const title[], const sub[])
{
    if (ny_BanTimer[playerid]) KillTimer(ny_BanTimer[playerid]);
    PlayerTextDrawSetString(playerid, ny_Ban[playerid][0], title);
    PlayerTextDrawSetString(playerid, ny_Ban[playerid][1], sub);
    PlayerTextDrawShow(playerid, ny_Ban[playerid][0]);
    PlayerTextDrawShow(playerid, ny_Ban[playerid][1]);
    ny_BanTimer[playerid] = SetTimerEx("NY_BannerHide", 3500, false, "i", playerid);
}

// ---------------------------------------------------------------- уборка
stock NY_CleanScene(playerid)
{
    NY_DropCar(playerid);
    NY_PromptHide(playerid);
    NY_HudHide(playerid);
    if (ny_BanTimer[playerid]) { KillTimer(ny_BanTimer[playerid]); ny_BanTimer[playerid] = 0; }
    PlayerTextDrawHide(playerid, ny_Ban[playerid][0]);
    PlayerTextDrawHide(playerid, ny_Ban[playerid][1]);
    ny_Busy[playerid] = false;
    if (ny_Timer[playerid]) { KillTimer(ny_Timer[playerid]); ny_Timer[playerid] = 0; }
    for (new i = 0; i < NY_NPCS; i++)
    {
        if (ny_Actor[playerid][i] != INVALID_ACTOR_ID)
        {
            DestroyActor(ny_Actor[playerid][i]);
            ny_Actor[playerid][i] = INVALID_ACTOR_ID;
        }
        if (ny_Label[playerid][i] != INVALID_3DTEXT_ID)
        {
            Delete3DTextLabel(ny_Label[playerid][i]);
            ny_Label[playerid][i] = INVALID_3DTEXT_ID;
        }
    }
    if (ny_Tree[playerid] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, ny_Tree[playerid]);
        ny_Tree[playerid] = INVALID_OBJECT_ID;
    }
    if (ny_Sleigh[playerid] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, ny_Sleigh[playerid]);
        ny_Sleigh[playerid] = INVALID_OBJECT_ID;
    }
}

stock NY_Reset(playerid)
{
    for (new i = 0; i < NY_NPCS; i++)
    {
        ny_Actor[playerid][i] = INVALID_ACTOR_ID;
        ny_Label[playerid][i] = INVALID_3DTEXT_ID;
    }
    ny_Tree[playerid] = INVALID_OBJECT_ID;
    ny_Sleigh[playerid] = INVALID_OBJECT_ID;
    ny_Timer[playerid] = 0;
    ny_Talked[playerid] = 0;
    ny_InQuest[playerid] = false;
    ny_Finale[playerid] = false;
    ny_Busy[playerid] = false;
    ny_HudOn[playerid] = false;
    ny_BanTimer[playerid] = 0;
    ny_PromptOn[playerid] = false;
    ny_PromptKey[playerid] = -1;
}

stock NY_ReturnPlayer(playerid)
{
    new hour;
    gettime(hour);
    SetPlayerPosEx(playerid, ny_Ret[playerid][0], ny_Ret[playerid][1], ny_Ret[playerid][2],
        ny_Ret[playerid][3], ny_RetInt[playerid], ny_RetVW[playerid], false);
    SetPVarInt(playerid, "ny_npc_cd", gettime() + 10);
    SetPlayerTime(playerid, hour, 0);
    SetPlayerWeather(playerid, 10);
}

// ---------------------------------------------------------------- диалоги
stock NY_ShowTalk(playerid, npc)
{
    new s = ny_Stage[playerid] - 1;
    new cap[96], ny_line[400], body[700];
    new Float:x, Float:y, Float:z, Float:px, Float:py, Float:pz;

    ny_Busy[playerid] = true;
    ny_TalkNpc[playerid] = npc;
    NY_PromptHide(playerid);
    PlayerPlaySound(playerid, 1083, 0.0, 0.0, 0.0);

    // житель поворачивается к игроку
    GetActorPos(ny_Actor[playerid][npc], x, y, z);
    GetPlayerPos(playerid, px, py, pz);
    SetActorFacingAngle(ny_Actor[playerid][npc], atan2(py - y, px - x) - 90.0);

    format(ny_line, sizeof ny_line, NY_Tpl[npc], NY_SpotName[NY_Route[s][npc]], NY_Hint[s], NY_Clue[s]);
    format(cap, sizeof cap, Y_ "%s", NY_Name[npc]);
    format(body, sizeof body, Y_ "%s" W_ ":\n\n" W_ "%s\n\n" G_ "Этап %d/%d | %s", NY_Name[npc], ny_line, s + 1, NY_STAGES, NY_SpotName[NY_Route[s][npc]]);
    ShowPlayerDialog(playerid, DLG_NY_TALK, DIALOG_STYLE_MSGBOX, cap, body, "Ответить", "Закрыть");
}

stock NY_ShowReply(playerid)
{
    new cap[96], list[200];
    ny_Busy[playerid] = true;
    format(cap, sizeof cap, Y_ "Ваш ответ " W_ "| %s", NY_Name[ny_TalkNpc[playerid]]);
    format(list, sizeof list, W_ "%s\n" W_ "%s\n" W_ "%s", NY_Reply[0], NY_Reply[1], NY_Reply[2]);
    ShowPlayerDialog(playerid, DLG_NY_REPLY, DIALOG_STYLE_LIST, cap, list, "Сказать", "Назад");
}

stock NY_ShowAnswer(playerid, reply)
{
    new s = ny_Stage[playerid] - 1;
    new npc = ny_TalkNpc[playerid];
    new ans[300], next[48], body[900], cap[96], cnt = 0;

    ny_Busy[playerid] = true;
    new k = NY_NextNpc(playerid, npc);
    if (k != -1) format(next, sizeof next, "%s", NY_SpotName[NY_Route[s][k]]);
    else if (s + 1 < NY_STAGES) format(next, sizeof next, "%s", NY_SpotName[NY_Route[s + 1][0]]);
    else format(next, sizeof next, "Новогодняя ёлка");

    if (reply == 0) format(ans, sizeof ans, "%s", NY_Ans0[npc]);
    else if (reply == 1) format(ans, sizeof ans, NY_Ans1[npc], next);
    else format(ans, sizeof ans, "%s", NY_Ans2[npc]);

    ny_Talked[playerid] |= (1 << npc);
    for (new i = 0; i < NY_NPCS; i++) if (ny_Talked[playerid] & (1 << i)) cnt++;
    NY_HudUpdate(playerid);

    format(cap, sizeof cap, Y_ "%s", NY_Name[npc]);
    format(body, sizeof body,
        Y_ "Вы" W_ ": %s\n\n" Y_ "%s" W_ ": %s\n\n" G_ "Выслушано жителей: " Y_ "%d" G_ "/%d",
        NY_Reply[reply], NY_Name[npc], ans, cnt, NY_NPCS);
    if (cnt == NY_NPCS) strcat(body, "\n\n" Y_ "Вы поговорили со всеми! Нажмите «Тест».", sizeof body);

    if (cnt == NY_NPCS) ShowPlayerDialog(playerid, DLG_NY_ANSWER, DIALOG_STYLE_MSGBOX, cap, body, "Тест", "Закрыть");
    else ShowPlayerDialog(playerid, DLG_NY_ANSWER, DIALOG_STYLE_MSGBOX, cap, body, "Понятно", "Закрыть");
}

stock NY_ShowQuiz(playerid)
{
    new s = ny_Stage[playerid] - 1;
    new w1 = (s + 7) % NY_STAGES, w2 = (s + 13) % NY_STAGES;
    new opt[3][48], k = 0, cap[96], list[200];

    ny_Busy[playerid] = true;
    NY_PromptHide(playerid);
    ny_QuizOk[playerid] = (s + playerid) % 3;
    for (new i = 0; i < 3; i++)
    {
        if (i == ny_QuizOk[playerid]) format(opt[i], 48, "%s", NY_Clue[s]);
        else
        {
            k++;
            if (k == 1) format(opt[i], 48, "%s", NY_Clue[w1]);
            else format(opt[i], 48, "%s", NY_Clue[w2]);
        }
    }
    format(cap, sizeof cap, Y_ "Тест: какую улику нашли? " W_ "(этап %d)", s + 1);
    format(list, sizeof list, W_ "%s\n" W_ "%s\n" W_ "%s", opt[0], opt[1], opt[2]);
    ShowPlayerDialog(playerid, DLG_NY_QUIZ, DIALOG_STYLE_LIST, cap, list, "Ответить", "Отмена");
}

// ---------------------------------------------------------------- дорога между жителями
stock NY_NextNpc(playerid, skip = -1)
{
    for (new i = 0; i < NY_NPCS; i++)
        if (i != skip && !(ny_Talked[playerid] & (1 << i))) return i;
    return -1;
}

stock NY_TargetSpot(playerid)
{
    new i = NY_NextNpc(playerid);
    if (i == -1) i = NY_NPCS - 1;
    new s = ny_Stage[playerid] - 1;
    if (s < 0) s = 0;
    if (s >= NY_STAGES) s = NY_STAGES - 1;
    return NY_Route[s][i];
}

stock NY_DropCar(playerid)
{
    if (!ny_Car[playerid]) return 0;
    if (IsPlayerInVehicle(playerid, ny_Car[playerid]))
    {
        new Float:x, Float:y, Float:z;
        GetPlayerPos(playerid, x, y, z);
        SetPlayerPos(playerid, x, y, z + 0.5);
    }
    DestroyVehicle(ny_Car[playerid]);
    ny_Car[playerid] = 0;
    DisablePlayerGPS(playerid);
    ny_GpsTicks[playerid] = 0;
    return 1;
}

// метка и машина до следующего жителя
// машина ставится в NY_CAR_DIST метрах от NPC, возле которого стоит игрок
stock NY_CarPos(playerid, &Float:x, &Float:y, &Float:z, &Float:ang)
{
    for (new i = 0; i < NY_SPOTS; i++)
    {
        if (!IsPlayerInRangeOfPoint(playerid, 8.0, NY_Spot[i][0], NY_Spot[i][1], NY_Spot[i][2])) continue;
        x = NY_Spot[i][0] + NY_CAR_DIST * floatsin(-NY_Spot[i][3], degrees);
        y = NY_Spot[i][1] + NY_CAR_DIST * floatcos(-NY_Spot[i][3], degrees);
        z = NY_Spot[i][2];
        ang = NY_Spot[i][3] + 90.0;
        return 1;
    }
    for (new i = 0; i < sizeof NY_StartPos; i++)
    {
        if (!IsPlayerInRangeOfPoint(playerid, 8.0, NY_StartPos[i][0], NY_StartPos[i][1], NY_StartPos[i][2])) continue;
        x = NY_StartPos[i][0] + NY_CAR_DIST * floatsin(-NY_StartPos[i][3], degrees);
        y = NY_StartPos[i][1] + NY_CAR_DIST * floatcos(-NY_StartPos[i][3], degrees);
        z = NY_StartPos[i][2];
        ang = NY_StartPos[i][3] + 90.0;
        return 1;
    }
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, ang);
    return 0;
}

// GPS-линия до текущего жителя
stock NY_Gps(playerid, const text[])
{
    new spot = NY_TargetSpot(playerid);
    EnablePlayerGPS(playerid, 0, NY_Spot[spot][0], NY_Spot[spot][1], NY_Spot[spot][2], text);
    return 1;
}

stock NY_GoNext(playerid)
{
    NY_DropCar(playerid);
    if (NY_NextNpc(playerid) == -1) return 0;

    new spot = NY_TargetSpot(playerid);
    new Float:x, Float:y, Float:z, Float:ang, msg[160];
    NY_CarPos(playerid, x, y, z, ang);

    new car = CreateVehicle(NY_CAR_MODEL, x, y, z + 0.5, ang, 1, 1, -1, 0, VEHICLE_ACTION_TYPE_NY);
    if (car != INVALID_VEHICLE_ID && car != 0)
    {
        ny_Car[playerid] = car;
        SetVehicleVirtualWorld(car, NY_VW + playerid);
        SetVehicleParam(car, V_ENGINE, VEHICLE_PARAM_ON);
        PutPlayerInVehicle(playerid, car, 0);
    }
    NY_Gps(playerid, "Житель отмечен на карте");
    // клиент может не нарисовать линию, пока грузит машину и мир: отправим ещё раз
    ny_GpsTicks[playerid] = 20;

    format(msg, sizeof msg, Y_ "[Новогодний Мир] " W_ "Следующий житель: " Y_ "%s" W_ ". Езжайте по метке. Пропала машина - /nycar", NY_SpotName[spot]);
    SendClientMessage(playerid, -1, msg);
    NY_HudShow(playerid);
    return 1;
}

stock NY_CheckArrive(playerid)
{
    if (!ny_Car[playerid] || !ny_InQuest[playerid]) return 0;
    new spot = NY_TargetSpot(playerid);
    if (!IsPlayerInRangeOfPoint(playerid, 15.0, NY_Spot[spot][0], NY_Spot[spot][1], NY_Spot[spot][2])) return 0;
    NY_DropCar(playerid);
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Вы на месте. Подойдите к жителю.");
    return 1;
}

CMD:nycar(playerid, params[])
{
    #pragma unused params
    if (!ny_InQuest[playerid] || ny_Finale[playerid] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 1;
    NY_GoNext(playerid);
    return 1;
}

// ---------------------------------------------------------------- этап
stock NY_StartStage(playerid)
{
    new s = ny_Stage[playerid] - 1;
    new msg[160];

    NY_CleanScene(playerid);
    ny_Talked[playerid] = 0;
    ny_AutoNpc[playerid] = 0;
    ny_InQuest[playerid] = true;
    ny_Finale[playerid] = false;

    SetPlayerVirtualWorld(playerid, NY_VW + playerid);
    SetCameraBehindPlayer(playerid);
    SetPlayerTime(playerid, 23, 0);
    SetPlayerWeather(playerid, 9);

    for (new i = 0; i < NY_NPCS; i++)
    {
        new spot = NY_Route[s][i];
        new Float:x = NY_Spot[spot][0], Float:y = NY_Spot[spot][1], Float:cz = NY_Spot[spot][2];
        new a = CreateActor(NY_Skin[i], x, y, cz, NY_Spot[spot][3]);
        if (a == INVALID_ACTOR_ID) continue;
        ny_Actor[playerid][i] = a;
        SetActorVirtualWorld(a, NY_VW + playerid);
        SetActorInvulnerable(a, true);
        ny_Label[playerid][i] = Create3DTextLabel(NY_Name[i], C_YEL, x, y, cz + 1.1, 20.0, NY_VW + playerid, 0);
    }

    format(msg, sizeof msg, Y_ "[Новогодний Мир] " W_ "Этап %d/%d: объезжайте жителей по всей карте.", s + 1, NY_STAGES);
    SendClientMessage(playerid, -1, msg);
    NY_HudShow(playerid);
    new ttl[32];
    format(ttl, sizeof ttl, "ЭТАП %d", s + 1);
    NY_Banner(playerid, ttl, NY_SpotName[NY_Route[s][0]]);
    PlayerPlaySound(playerid, 1058, 0.0, 0.0, 0.0);
    NY_GoNext(playerid);
}

// ---------------------------------------------------------------- финал: полёт
stock NY_Finish(playerid)
{
    NY_CleanScene(playerid);
    ny_InQuest[playerid] = false;
    ny_Finale[playerid] = false;
    ny_Stage[playerid] = NY_STAGES + 1;
    NY_Save(playerid);
    NY_ReturnPlayer(playerid);
    PlayerPlaySound(playerid, 1058, 0.0, 0.0, 0.0);
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Вы прошли все 25 этапов! С Новым годом!");
    GameTextForPlayer(playerid, "~y~S NOVYM GODOM!", 5000, 5);
}

public NY_Fly(playerid)
{
    if (!IsPlayerConnected(playerid) || ny_Sleigh[playerid] == INVALID_OBJECT_ID) return 0;
    new Float:x, Float:y, Float:z;
    GetPlayerObjectPos(playerid, ny_Sleigh[playerid], x, y, z);
    SetActorPos(ny_Actor[playerid][0], x - 0.4, y, z + 1.3);
    SetActorPos(ny_Actor[playerid][1], x + 0.4, y, z + 1.3);
    SetPlayerCameraLookAt(playerid, x, y, z, CAMERA_CUT);
    ny_FlyTicks[playerid]++;
    if (ny_FlyTicks[playerid] > 10 && !IsPlayerObjectMoving(playerid, ny_Sleigh[playerid]))
        NY_Finish(playerid);
    return 1;
}

public NY_Board(playerid)
{
    if (!IsPlayerConnected(playerid) || ny_Sleigh[playerid] == INVALID_OBJECT_ID) return 0;
    new Float:x, Float:y, Float:z;
    GetPlayerObjectPos(playerid, ny_Sleigh[playerid], x, y, z);
    for (new i = 0; i < 2; i++)
    {
        SetActorPos(ny_Actor[playerid][i], x + (i == 0 ? -0.4 : 0.4), y, z + 1.3);
        ClearActorAnimations(ny_Actor[playerid][i]);
        ApplyActorAnimation(ny_Actor[playerid][i], "PED", "SEAT_IDLE", 4.1, 1, 0, 0, 1, 0);
    }
    ny_FlyTicks[playerid] = 0;
    SetPlayerCameraPos(playerid, FIN_TX - 14.0, FIN_TY - 10.0, FIN_TZ + 4.0);
    SetPlayerCameraLookAt(playerid, x, y, z, CAMERA_CUT);
    MovePlayerObject(playerid, ny_Sleigh[playerid], x + 160.0, y + 90.0, z + 90.0, 9.0);
    ny_Timer[playerid] = SetTimerEx("NY_Fly", 50, true, "i", playerid);
    return 1;
}

stock NY_StartFlight(playerid)
{
    ny_Sleigh[playerid] = CreatePlayerObject(playerid, MODEL_SLEIGH, FIN_TX + 6.0, FIN_TY, FIN_TZ, 0.0, 0.0, 90.0);
    for (new i = 0; i < 2; i++)
    {
        SetActorFacingAngle(ny_Actor[playerid][i], 270.0);
        ApplyActorAnimation(ny_Actor[playerid][i], "PED", "JUMP_LAUNCH", 4.1, 0, 1, 1, 1, 0);
    }
    SetTimerEx("NY_Board", 900, false, "i", playerid);
}

// ---------------------------------------------------------------- финал: проводы
public NY_Walk(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    new arrived = 0;
    for (new i = 0; i < 2; i++)
    {
        new a = ny_Actor[playerid][i];
        new Float:ax, Float:ay, Float:az;
        GetActorPos(a, ax, ay, az);
        new Float:tx = FIN_TX - 3.0;
        new Float:ty = FIN_TY + ((i == 0) ? 1.2 : -1.2);
        new Float:dx = tx - ax, Float:dy = ty - ay;
        new Float:d = floatsqroot(dx * dx + dy * dy);
        if (d < 0.6) { arrived++; continue; }
        if (!IsPlayerInRangeOfPoint(playerid, 12.0, ax, ay, az)) continue; // ждут игрока
        new Float:k = 0.32 / d;
        SetActorPos(a, ax + dx * k, ay + dy * k, az);
        SetActorFacingAngle(a, atan2(dy, dx) - 90.0);
    }
    if (arrived == 2)
    {
        KillTimer(ny_Timer[playerid]);
        ny_Timer[playerid] = 0;
        for (new i = 0; i < 2; i++)
        {
            ClearActorAnimations(ny_Actor[playerid][i]);
            SetActorFacingAngle(ny_Actor[playerid][i], 270.0);
        }
        new bye[600];
        strcat(bye, Y_ "Дед Мороз" W_ ": Вот и наша ёлка, друг! Вор пойман, а подарки вернулись домой.\n\n", sizeof bye);
        strcat(bye, Y_ "Снегурочка" W_ ": Спасибо тебе за смелость! Мы всегда будем помнить, как ты нас выручил.\n\n", sizeof bye);
        strcat(bye, Y_ "Дед Мороз" W_ ": С Новым годом! Нам пора, у оленей впереди долгая ночь.\n\n", sizeof bye);
        strcat(bye, Y_ "Снегурочка" W_ ": Прощай и до встречи в следующем году!", sizeof bye);
        ShowPlayerDialog(playerid, DLG_NY_BYE, DIALOG_STYLE_MSGBOX, Y_ "Новогодний Мир " W_ "| Прощание", bye, "Попрощаться", "");
    }
    return 1;
}

stock NY_BeginWalk(playerid)
{
    for (new i = 0; i < 2; i++)
        ApplyActorAnimation(ny_Actor[playerid][i], "PED", "WALK_player", 4.1, 1, 1, 1, 1, 0);
    ny_Timer[playerid] = SetTimerEx("NY_Walk", 100, true, "i", playerid);
}

stock NY_StartFinale(playerid)
{
    NY_CleanScene(playerid);
    ny_Finale[playerid] = true;
    ny_InQuest[playerid] = true;

    SetPlayerPosEx(playerid, FIN_PX, FIN_PY, FIN_PZ + 0.5, 270.0, 0, NY_VW + playerid);
    SetCameraBehindPlayer(playerid);

    ny_Tree[playerid] = CreatePlayerObject(playerid, MODEL_TREE, FIN_TX, FIN_TY, FIN_TZ, 0.0, 0.0, 0.0);
    for (new i = 0; i < 2; i++)
    {
        new a = CreateActor((i == 0) ? SKIN_SANTA : SKIN_SNEG,
            FIN_PX + 2.0, FIN_PY + ((i == 0) ? 1.5 : -1.5), FIN_PZ, 270.0);
        ny_Actor[playerid][i] = a;
        SetActorVirtualWorld(a, NY_VW + playerid);
        SetActorInvulnerable(a, true);
    }
    new intro[400];
    strcat(intro, Y_ "Дед Мороз" W_ ": Ты нашёл Вора в чёрной маске, и подарки спасены!\n\n", sizeof intro);
    strcat(intro, Y_ "Снегурочка" W_ ": Мы проводим тебя до новогодней ёлки. Иди за нами!", sizeof intro);
    ShowPlayerDialog(playerid, DLG_NY_INTRO, DIALOG_STYLE_MSGBOX, Y_ "Новогодний Мир " W_ "| Финал", intro, "Идём", "");
}

stock NY_StageDone(playerid)
{
    new s = ny_Stage[playerid];
    NY_Prize(playerid, s);
    if (s >= NY_STAGES)
    {
        ny_Stage[playerid] = NY_STAGES + 1;
        NY_Save(playerid);
        NY_Prize(playerid, NY_STAGES + 1);
        NY_StartFinale(playerid);
        return 1;
    }
    ny_Stage[playerid]++;
    NY_Save(playerid);
    PlayerPlaySound(playerid, 1057, 0.0, 0.0, 0.0);
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Тест пройден! Переходим к следующему этапу.");
    NY_StartStage(playerid);
    return 1;
}

stock NY_TryTalk(playerid)
{
    if (!ny_InQuest[playerid] || ny_Finale[playerid] || ny_Busy[playerid]) return 0;
    new i = NY_FindNpc(playerid);
    if (i == -1) return 0;
    if (ny_Talked[playerid] == 255) NY_ShowQuiz(playerid);
    else NY_ShowTalk(playerid, i);
    return 1;
}

public NY_PromptTick()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        if (!IsPlayerConnected(p)) continue;
        NY_CheckArrive(p);
        if (ny_GpsTicks[p] > 0)
        {
            ny_GpsTicks[p]--;
            // через 1,5 и 5 секунд после выдачи метки (тик 250 мс)
            if ((ny_GpsTicks[p] == 14 || ny_GpsTicks[p] == 0) && ny_InQuest[p] && !ny_Finale[p]
                && NY_NextNpc(p) != -1) NY_Gps(p, "");
        }
        if (!ny_InQuest[p] || ny_Finale[p] || ny_Busy[p]) { NY_PromptHide(p); continue; }
        new i = NY_FindNpc(p);
        if (i == -1) ny_AutoNpc[p] = 0;
        else if (ny_AutoNpc[p] != i + 1)
        {
            ny_AutoNpc[p] = i + 1;
            NY_TryTalk(p);
            continue;
        }
        if (i == -1) NY_PromptHide(p);
        else if (!NY_PromptShow(p, i, ny_Talked[p] == 255)) NY_PromptPulse(p);
    }
    return 1;
}

// ---------------------------------------------------------------- колбэки
stock NY_Init()
{
    if (!fexist(NY_PRIZE_FILE)) NY_CreateDefaultPrizes();
    for (new i = 0; i < MAX_PLAYERS; i++) NY_Reset(i);
    for (new i = 0; i < sizeof NY_StartPos; i++)
    {
        CreateActorEx("НОВОГОДНИЙ МИР", "Подойдите, чтобы начать квест", SKIN_SANTA,
            NY_StartPos[i][0], NY_StartPos[i][1], NY_StartPos[i][2], NY_StartPos[i][3]);
        ny_StartArea[i] = CreateDynamicSphere(NY_StartPos[i][0], NY_StartPos[i][1], NY_StartPos[i][2], 2.0, 0, 0);
    }
    SetTimer("NY_PromptTick", 250, true);
    print("[Новогодний Мир] загружен: 25 этапов");
    return 1;
}

stock NY_OnConnect(playerid)
{
    NY_Reset(playerid);
    ny_Ui[playerid] = false;
    NY_Load(playerid);
    return 1;
}

stock NY_OnDisconnect(playerid)
{
    NY_CleanScene(playerid);
    NY_Reset(playerid);
    ny_Ui[playerid] = false;
    return 1;
}

// смерть прерывает квест, прогресс сохранён
stock NY_OnDeath(playerid)
{
    if (!ny_InQuest[playerid]) return 1;
    NY_CleanScene(playerid);
    ny_InQuest[playerid] = false;
    ny_Finale[playerid] = false;
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Квест прерван. Продолжить: /ny");
    return 1;
}

stock NY_AtStartNpc(playerid)
{
    for (new i = 0; i < sizeof NY_StartPos; i++)
        if (IsPlayerInRangeOfPoint(playerid, 4.0, NY_StartPos[i][0], NY_StartPos[i][1], NY_StartPos[i][2])) return 1;
    return 0;
}

stock NY_OnEnterArea(playerid, areaid)
{
    for (new i = 0; i < sizeof NY_StartPos; i++)
    {
        if (areaid != ny_StartArea[i]) continue;
        if (!IsPlayerLogged(playerid) || ny_InQuest[playerid] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT
            || GetPVarInt(playerid, "ny_npc_cd") > gettime()) return 1;
        ShowPlayerDialog(playerid, DLG_NY_NPC, DIALOG_STYLE_MSGBOX, Y_ "Новогодний Мир",
            W_ "Вор в чёрной маске крадёт подарки! Начать или продолжить квест?", "Начать", "Отмена");
        return 1;
    }
    return 0;
}

stock NY_OnKey(playerid, newkeys, oldkeys)
{
    if (NY_PRESSED(KEY_YES)) NY_TryTalk(playerid);
    return 1;
}

CMD:ny(playerid, params[])
{
    #pragma unused params
    if (!IsPlayerLogged(playerid)) return 1;
        if (ny_InQuest[playerid])
        {
            SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Вы уже в квесте. Выход: /nyexit");
            return 1;
        }
        if (ny_Stage[playerid] > NY_STAGES)
        {
            SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Вы уже прошли весь квест. С Новым годом!");
            return 1;
        }
        if (IsPlayerInAnyVehicle(playerid))
        {
            SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Выйдите из транспорта, чтобы начать квест.");
            return 1;
        }
        if (GetPlayerVirtualWorld(playerid) || GetPlayerInterior(playerid) || IsPlayerInJob(playerid)
            || GetPlayerSuspect(playerid) || gStormTrial[playerid][stCar])
        {
            SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Квест можно начать только на улице, без работы, розыска и гонки.");
            return 1;
        }
        if (!ny_Ui[playerid])
        {
            NY_PromptCreate(playerid);
            NY_HudCreate(playerid);
            ny_Ui[playerid] = true;
        }
        new bool:first = (ny_Stage[playerid] < 1);
        if (first) ny_Stage[playerid] = 1;

        GetPlayerPos(playerid, ny_Ret[playerid][0], ny_Ret[playerid][1], ny_Ret[playerid][2]);
        GetPlayerFacingAngle(playerid, ny_Ret[playerid][3]);
        ny_RetInt[playerid] = GetPlayerInterior(playerid);
        ny_RetVW[playerid] = GetPlayerVirtualWorld(playerid);

        if (first)
        {
            NY_Save(playerid);
            new wl[700];
            strcat(wl, Y_ "Новогодний Мир" W_ "\n\n", sizeof wl);
            strcat(wl, "Под Новый год в городе орудует " Y_ "Вор в чёрной маске" W_ ": он крадёт подарки у игроков.\n", sizeof wl);
            strcat(wl, "Дед Мороз и Снегурочка просят помощи. Опрашивайте жителей, собирайте улики и отвечайте на вопросы.\n\n", sizeof wl);
            strcat(wl, G_ "Вас ждут " Y_ "25 этапов" G_ ", за каждый этап полагается приз. Говорить с жителями: клавиша " Y_ "Y" G_ ".", sizeof wl);
            ShowPlayerDialog(playerid, DLG_NY_WELCOME, DIALOG_STYLE_MSGBOX, Y_ "Новогодний Мир " W_ "| Сюжет", wl, "Начать", "Отмена");
            return 1;
        }
        NY_StartStage(playerid);
        return 1;
}

CMD:nyexit(playerid, params[])
{
    #pragma unused params
    if (!ny_InQuest[playerid]) return 1;
    NY_CleanScene(playerid);
    ny_InQuest[playerid] = false;
    ny_Finale[playerid] = false;
    NY_ReturnPlayer(playerid);
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Вы вышли из квеста. Прогресс сохранён.");
    return 1;
}

CMD:nyreset(playerid, params[])
{
    #pragma unused params
    if (GetPlayerAdminEx(playerid) < 1 && !IsPlayerAdmin(playerid)) return 1;
    if (ny_InQuest[playerid]) return SendClientMessage(playerid, -1, "Сначала /nyexit");
    ny_Stage[playerid] = 0;
    NY_Save(playerid);
    SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Прогресс сброшен.");
    return 1;
}

stock NY_OnDialog(playerid, dialogid, response, listitem)
{
    if (dialogid == DLG_NY_NPC)
    {
        if (response && NY_AtStartNpc(playerid)) callcmd::ny(playerid, "");
        return 1;
    }
    switch (dialogid)
    {
        case DLG_NY_TALK:
        {
            if (response) NY_ShowReply(playerid);
            else ny_Busy[playerid] = false;
            return 1;
        }
        case DLG_NY_REPLY:
        {
            if (!response) { ny_Busy[playerid] = false; return 1; }
            NY_ShowAnswer(playerid, listitem);
            return 1;
        }
        case DLG_NY_ANSWER:
        {
            if (ny_InQuest[playerid] && ny_Talked[playerid] != 255) NY_GoNext(playerid);
            ny_Busy[playerid] = false;
            if (response && ny_Talked[playerid] == 255) NY_ShowQuiz(playerid);
            return 1;
        }
        case DLG_NY_WELCOME:
        {
            if (response && !ny_InQuest[playerid] && ny_Stage[playerid] >= 1 && ny_Stage[playerid] <= NY_STAGES) NY_StartStage(playerid);
            return 1;
        }
        case DLG_NY_QUIZ:
        {
            if (!ny_InQuest[playerid] || !ny_Busy[playerid] || ny_Talked[playerid] != 255) return 1;
            ny_Busy[playerid] = false;
            if (!response) return 1;
            if (listitem == ny_QuizOk[playerid]) NY_StageDone(playerid);
            else
            {
                SendClientMessage(playerid, -1, Y_ "[Новогодний Мир] " W_ "Неверно! Вспомните, что говорили жители.");
                NY_ShowQuiz(playerid);
            }
            return 1;
        }
        case DLG_NY_INTRO:
        {
            if (ny_Finale[playerid] && !ny_Timer[playerid]) NY_BeginWalk(playerid);
            return 1;
        }
        case DLG_NY_BYE:
        {
            if (ny_Finale[playerid] && ny_Sleigh[playerid] == INVALID_OBJECT_ID) NY_StartFlight(playerid);
            return 1;
        }
    }
    return 0;
}
