import telebot
import time
import ftplib
import requests
import io
import json
import os
import threading
import random
import uuid
import zipfile
import subprocess
from telebot.types import (InlineKeyboardMarkup, InlineKeyboardButton, 
                           ReplyKeyboardMarkup, KeyboardButton, WebAppInfo)
from fastapi import FastAPI, File, UploadFile, HTTPException, BackgroundTasks
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

# --- НАСТРОЙКИ ---
TOKEN = "8973057272:AAFrtVaf3sOpatMwFyAKsVNgDd4WcGs1uWM" 
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com")
ADMIN_ID = 123456789 
ADMIN_USERNAME = "@Xiro_Love"
HOST_USER_ID = "srv-dceru729lscs73erlhjg"
GITHUB_TOKEN = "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"
GITHUB_REPO = "askovpavel333-blip/xiro-decompiler"
TEMP_DIR = "./temp_uploads"
MAX_SIZE = 100 * 1024 * 1024

# --- ИНИЦИАЛИЗАЦИЯ ---
bot = telebot.TeleBot(TOKEN)
app = FastAPI()
app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])
os.makedirs(TEMP_DIR, exist_ok=True)

# --- МОДЕЛЬ ДЛЯ MINI APP ---
class BuildRequest(BaseModel):
    user_id: int
    ftp_ip: str
    ftp_login: str
    ftp_pass: str
    db_host: str
    db_login: str
    db_pass: str
    db_name: str
    srv_name: str
    srv_ip: str
    theme: str
    bonus_money: str
    bonus_donate: str
    bonus_level: str

# --- БАЗА ДАННЫХ БОТА ---
user_data = {}
promocodes = {}
promo_lock = threading.Lock()

def load_data():
    global user_data, promocodes
    try:
        with open("bot_data.json", "r") as f:
            data = json.load(f)
            user_data = {int(k): v for k, v in data.get("users", {}).items()}
            promocodes = data.get("promos", {})
    except FileNotFoundError: pass

def save_data():
    try:
        with open("bot_data.json", "w") as f:
            json.dump({"users": user_data, "promos": promocodes}, f)
    except Exception: pass

def auto_save():
    while True:
        time.sleep(10)
        save_data()

def get_user(uid):
    if uid not in user_data: user_data[uid] = {}
    return user_data[uid]

def send_with_banner(chat_id, text, markup=None):
    try:
        with open('banner.jpg', 'rb') as photo:
            if markup: bot.send_photo(chat_id, photo, caption=text, reply_markup=markup, parse_mode='HTML')
            else: bot.send_photo(chat_id, photo, caption=text, parse_mode='HTML')
    except FileNotFoundError:
        if markup: bot.send_message(chat_id, text, reply_markup=markup, parse_mode='HTML')
        else: bot.send_message(chat_id, text, parse_mode='HTML')

# --- КЛАВИАТУРЫ БОТА ---
def get_main_keyboard():
    markup = ReplyKeyboardMarkup(resize_keyboard=True)
    markup.add(KeyboardButton("🚀 Открыть Декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL)))
    markup.add(KeyboardButton("🛠 Создать проект"), KeyboardButton("🛒 Магазин"))
    markup.add(KeyboardButton("⚙️ Pawn Компилятор"), KeyboardButton("👤 Профиль"))
    markup.add(KeyboardButton("🎰 Слоты"), KeyboardButton("🪙 Монетка"), KeyboardButton("🎟 Промо"))
    markup.add(KeyboardButton("ℹ️ Помощь"), KeyboardButton("👨‍💻 Админ"))
    return markup

def get_main_inline():
    markup = InlineKeyboardMarkup()
    markup.row(InlineKeyboardButton("🛠 Создать проект", callback_data="menu_create_project"), InlineKeyboardButton("🛒 Магазин", callback_data="systems_store"))
    markup.row(InlineKeyboardButton("⚙️ Pawn Компилятор", callback_data="pawn_compiler"), InlineKeyboardButton("👤 Профиль", callback_data="profile"))
    markup.row(InlineKeyboardButton("🎰 Слоты", callback_data="roll_dice"), InlineKeyboardButton("🪙 Монетка", callback_data="coin_flip"), InlineKeyboardButton("🎟 Промо", callback_data="enter_promo"))
    markup.row(InlineKeyboardButton("ℹ️ Помощь", callback_data="help_menu"), InlineKeyboardButton("👨‍💻 Админ", url=f"https://t.me/{ADMIN_USERNAME.replace('@', '')}"))
    return markup

# --- БОТ: КОМАНДЫ И ТЕКСТ ---

@bot.message_handler(commands=['start', 'help'])
def start(message):
    cid = message.chat.id
    get_user(cid)['username'] = message.from_user.username
    text = (
        "⚡️ <b>XIRO DECOMPILER</b> ⚡️\n\n"
        "🚀 <i>Соберите свой бесплатный проект прямо в Mini App или декомпилируйте файлы.</i>\n\n"
        "👇 <b>Выберите действие ниже:</b>"
    )
    send_with_banner(cid, text, get_main_inline())
    bot.send_message(cid, "Управление доступно по кнопкам внизу 👇", reply_markup=get_main_keyboard())

@bot.message_handler(func=lambda msg: msg.text in ["🛠 Создать проект", "🛒 Магазин", "⚙️ Pawn Компилятор", "👤 Профиль", "🎰 Слоты", "🪙 Монетка", "🎟 Промо", "ℹ️ Помощь", "👨‍💻 Админ"])
def handle_reply_buttons(message):
    text = message.text
    cid = message.chat.id
    if text == "🛠 Создать проект": callback_handler_dummy(cid, "menu_create_project")
    elif text == "🛒 Магазин": callback_handler_dummy(cid, "systems_store")
    elif text == "⚙️ Pawn Компилятор": callback_handler_dummy(cid, "pawn_compiler")
    elif text == "👤 Профиль": callback_handler_dummy(cid, "profile")
    elif text == "🎰 Слоты": callback_handler_dummy(cid, "roll_dice")
    elif text == "🪙 Монетка": callback_handler_dummy(cid, "coin_flip")
    elif text == "🎟 Промо": callback_handler_dummy(cid, "enter_promo")
    elif text == "ℹ️ Помощь": callback_handler_dummy(cid, "help_menu")
    elif text == "👨‍💻 Админ": bot.send_message(cid, f"Связь с админом: {ADMIN_USERNAME}")

def callback_handler_dummy(cid, action):
    u = get_user(cid)
    if action == "menu_create_project":
        markup = InlineKeyboardMarkup()
        markup.add(InlineKeyboardButton("🚀 Открыть Бесплатный Проект", web_app=WebAppInfo(url=f"{WEBAPP_URL}?tab=build")))
        bot.send_message(cid, "🛠 <b>Создание нового проекта</b>\n\nВсе проекты теперь <b>БЕСПЛАТНЫ</b>!\nНажмите кнопку ниже, чтобы заполнить данные в Mini App и собрать АПК.", reply_markup=markup, parse_mode="HTML")
    
    elif action == "systems_store":
        markup = InlineKeyboardMarkup()
        markup.add(InlineKeyboardButton("💎 Система VIP (Бесплатно)", callback_data="get_free_vip"))
        markup.add(InlineKeyboardButton("🚘 Система Гаражей (Бесплатно)", callback_data="get_free_garage"))
        markup.add(InlineKeyboardButton("🔙 Назад", callback_data="back_to_main"))
        bot.send_message(cid, "🛒 <b>Магазин скриптов</b>\n\nВсе товары теперь <b>БЕСПЛАТНЫ</b>! Выбирайте любой:", reply_markup=markup, parse_mode="HTML")
        
    elif action == "pawn_compiler":
        bot.send_message(cid, "⚙️ <b>Pawn Компилятор</b>\n\nОтправьте мне файл <code>.pwn</code>, и я скомпилирую его.", parse_mode="HTML")
        u['state'] = "waiting_pwn_file"
        
    elif action == "profile":
        bot.send_message(cid, f"👤 <b>Профиль</b>\nID: <code>{cid}</code>\nСтатус: 🟢 Активен\nЛимит файлов: 100 МБ", parse_mode="HTML")
        
    elif action == "roll_dice": bot.send_dice(cid, emoji="🎰")
    elif action == "coin_flip": bot.send_message(cid, "🪙 Выпал Орел!")
    elif action == "enter_promo": bot.send_message(cid, "🎟 Введите промокод текстом:"); u['state'] = "waiting_promo"
    elif action == "help_menu": bot.send_message(cid, "Для сборки проекта используйте кнопку «🚀 Открыть Бесплатный Проект».")

@bot.callback_query_handler(func=lambda call: True)
def callback_inline(call):
    cid = call.message.chat.id
    if call.data == "back_to_main":
        bot.delete_message(cid, call.message.message_id)
        start(call.message)
    elif call.data.startswith("get_free_"):
        bot.answer_callback_query(call.id, "✅ Скрипт успешно выдан! (Заглушка)", show_alert=True)

# --- FASTAPI (API для Mini App) ---

@app.post("/api/build")
async def api_build(data: BuildRequest, background_tasks: BackgroundTasks):
    background_tasks.add_task(process_build_request, data)
    return {"success": True}

def process_build_request(data: BuildRequest):
    cid = data.user_id
    try:
        bot.send_message(cid, f"⚙️ <b>Подключение к FTP...</b>\nСервер: {data.srv_name}", parse_mode="HTML")
        
        ftp = ftplib.FTP()
        ftp.connect(data.ftp_ip, timeout=120)
        ftp.login(data.ftp_login, data.ftp_pass)
        ftp.set_pasv(True)
        
        if ":" in data.srv_ip:
            ip_parts = data.srv_ip.split(":")
            srv_ip_clean, srv_port = ip_parts[0], ip_parts[1]
        else:
            srv_ip_clean, srv_port = data.srv_ip, "7777"

        # Генерация server.cfg
        cfg_content = (
            f"echo Executing Server Config...\nlanmode 0\nquery 1\nrcon_password bybapassword123\nmaxplayers 50\nbind {srv_ip_clean}\nport {srv_port}\nhostname {data.srv_name}\ngamemode0 Tomaris 1\nplugins mysql streamer sscanf\nmysql_host {data.db_host}\nmysql_user {data.db_login}\nmysql_pass {data.db_pass}\nmysql_db {data.db_name}\n"
)
        cfg_io = io.BytesIO(cfg_content.encode('utf-8'))
        ftp.storbinary('STOR server.cfg', cfg_io)
        
        # Заливка папки modbyba
        if os.path.exists("modbyba"):
            for item in os.listdir("modbyba"):
                if item in ["byba.sql", "server.cfg"]: continue
                local_path = os.path.join("modbyba", item)
                if os.path.isfile(local_path):
                    with open(local_path, 'rb') as f: ftp.storbinary(f'STOR {item}', f)
                    
        # База
        try: ftp.cwd('scriptfiles')
        except:
            ftp.mkd('scriptfiles')
            ftp.cwd('scriptfiles')
        ini_content = f"host = {data.db_host}\nusername = {data.db_login}\npassword = {data.db_pass}\ndatabase = {data.db_name}\n"
        ini_io = io.BytesIO(ini_content.encode('utf-8'))
        ftp.storbinary('STOR bymisters_mysql_settings.ini', ini_io)
        ftp.cwd('..')
        ftp.quit()
        
        bot.send_message(cid, "✅ <b>Мод успешно залит на FTP!</b>\n⏳ Запускаю сборку лаунчера через GitHub Actions...", parse_mode="HTML")
        
        # GitHub Actions
        gh_headers = {"Authorization": f"Bearer {GITHUB_TOKEN}", "Accept": "application/vnd.github.v3+json"}
        gist_data = {"description": f"Config for {data.srv_name}", "public": True, "files": {"settings.json": {"content": json.dumps({"ip": srv_ip_clean, "port": int(srv_port), "theme": data.theme, "money": data.bonus_money, "donate": data.bonus_donate, "level": data.bonus_level})}}}
        
        gist_resp = requests.post("https://api.github.com/gists", headers=gh_headers, json=gist_data)
        if gist_resp.status_code != 201: raise Exception(f"Ошибка GitHub Gist: {gist_resp.text}")
        gist_url = gist_resp.json()['files']['settings.json']['raw_url']
        
        # Отправляем запрос в GitHub Actions (версия 16.92)
        gh_data = {
            "ref": "main", 
            "inputs": {
                "server_name": data.srv_name, 
                "api_link": gist_url, 
                "chat_id": str(cid),
                "version": "16.92" 
            }
        }
        
        gh_resp = requests.post(f"https://api.github.com/repos/{GITHUB_REPO}/actions/workflows/build.yml/dispatches", headers=gh_headers, json=gh_data)
        
        if gh_resp.status_code == 204:
            markup = InlineKeyboardMarkup().add(InlineKeyboardButton("📄 JSON конфиг", url=gist_url))
            bot.send_message(cid, "🎉 <b>Сборка лаунчера запущена!</b>\n\nGitHub Actions собирает APK версии 16.92. Ожидайте ссылку на скачивание в этом чате (займет 3-5 минут).", reply_markup=markup, parse_mode="HTML")
        else:
            raise Exception(f"Ошибка GitHub Action: {gh_resp.text}")

    except Exception as e:
        bot.send_message(cid, f"❌ <b>Ошибка при сборке:</b>\n<code>{str(e)}</code>", parse_mode="HTML")

# --- ФАЙЛОВЫЕ ОПЕРАЦИИ (Декомпилятор) ---
@app.get("/")
def read_index(): return FileResponse("index.html")

@app.get("/download/{file_id}")
def download_file(file_id: str):
    zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
    if os.path.exists(zip_path): return FileResponse(zip_path, media_type="application/zip", filename=f"decompiled_{file_id}.zip")
    raise HTTPException(status_code=404, detail="Файл не найден")

@app.post("/upload")
async def upload_file(file: UploadFile = File(...)):
    ext = os.path.splitext(file.filename)[1].lower()
    if ext not in ('.amx', '.so'): raise HTTPException(status_code=400, detail="Only .amx and .so allowed")

    file_id = str(uuid.uuid4())
    file_path = os.path.join(TEMP_DIR, f"{file_id}{ext}")
    zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
    
    size = 0
    with open(file_path, "wb") as buffer:
        while chunk := await file.read(1024 * 1024):
            size += len(chunk)
            if size > MAX_SIZE:
                os.remove(file_path)
                raise HTTPException(status_code=413, detail="File too large")
            buffer.write(chunk)

    try:
        if ext == '.amx':
            subprocess.run(["python", "-m", "amx2pwn", file_path, "--utf8"], capture_output=True, text=True, timeout=300)
            pwn_file = file_path.replace('.amx', '.pwn')
            if not os.path.exists(pwn_file): raise Exception("amx2pwn error")
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.write(pwn_file, arcname="decompiled.pwn")
            os.remove(pwn_file)

        elif ext == '.so':
            with open(file_path, "rb") as f: raw_data = f.read()
            strings_text, buf = [], bytearray()
            for b in raw_data:
                if 32 <= b < 127 or b in (9, 10, 13): buf.append(b)
                else:
                    if len(buf) >= 4: strings_text.append(buf.decode('latin-1'))
                    buf.clear()
            strings_content = "\n".join(strings_text[:50000])
            disasm_text = []
            try:
                md = Cs(CS_ARCH_X86, CS_MODE_64)
                for insn in md.disasm(raw_data[:2*1024*1024], 0x1000):
                    disasm_text.append(f"0x{insn.address:x}:\t{insn.mnemonic}\t{insn.op_str}")
            except Exception as e: disasm_text.append(f"Error: {e}")
            disasm_content = "\n".join(disasm_text)
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.writestr("strings.txt", strings_content.encode('utf-8'))
                zf.writestr("disassembly.asm", disasm_content.encode('utf-8'))

        return JSONResponse(content={"success": True, "file_id": file_id})
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
    finally:
        if os.path.exists(file_path): os.remove(file_path)

# --- ЗАПУСК ---
def run_bot():
    print("Бот XIRO DECOMPILER запущен...")
    while True:
        try: bot.polling(none_stop=True, timeout=60)
        except Exception as e:
            print(f"Ошибка сети: {e}")
            time.sleep(5)

@app.on_event("startup")
def startup_event():
    load_data()
    threading.Thread(target=auto_save, daemon=True).start()
    threading.Thread(target=run_bot, daemon=True).start()
