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
from telebot.types import (InlineKeyboardMarkup, InlineKeyboardButton, LabeledPrice,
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
    srv_name: str
    srv_ip: str
    ftp_ip: str
    ftp_auth: str
    db_auth: str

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

# --- КЛАВИАТУРЫ ---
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
        "🚀 <i>Мы соберем, настроим и запустим Ваш проект за пару минут в автоматическом режиме. А также декомпилируем ваши файлы!</i>\n\n"
        "👇 <b>Выберите действие ниже или нажмите кнопку внизу для запуска Mini App:</b>"
    )
    send_with_banner(cid, text, get_main_inline())
    bot.send_message(cid, "Мини-приложение доступно по кнопке внизу 👇", reply_markup=get_main_keyboard())

# Обработчики текста с нижней клавиатуры (дублируют Inline)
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
        sm = InlineKeyboardMarkup().add(InlineKeyboardButton("⭐️ Купить за звезды", callback_data="pay_stars"), InlineKeyboardButton("💳 Оплатить картой", callback_data="pay_card"))
        bot.send_message(cid, "🛠 <b>Создание нового проекта</b>\n\nВыберите способ оплаты:", reply_markup=sm, parse_mode="HTML")
    elif action == "systems_store":
        sm = InlineKeyboardMarkup().add(InlineKeyboardButton("💎 VIP — 100₽", callback_data="buy_sys_vip")).add(InlineKeyboardButton("🚘 Гаражи — 150₽", callback_data="buy_sys_garage"))
        bot.send_message(cid, "🛒 <b>Магазин</b>\nВыбирай:", reply_markup=sm, parse_mode="HTML")
    elif action == "pawn_compiler":
        sm = InlineKeyboardMarkup().add(InlineKeyboardButton("⭐️ За 25 звезд", callback_data="pay_pawn_stars"))
        bot.send_message(cid, "⚙️ <b>Pawn Компилятор</b>\nСтоимость: 25 звезд.", reply_markup=sm, parse_mode="HTML")
    elif action == "profile":
        status = "🟢 Готов" if u.get('can_setup') else "🔴 Ожидает оплаты"
        bot.send_message(cid, f"👤 <b>Профиль</b>\nID: <code>{cid}</code>\nСтатус: {status}", parse_mode="HTML")
    elif action == "roll_dice":
        bot.send_dice(cid, emoji="🎰")
    elif action == "coin_flip":
        bot.send_message(cid, "🪙 Выпал Орел!")
    elif action == "enter_promo":
        bot.send_message(cid, "🎟 Введите промокод текстом:")
        u['state'] = "waiting_promo"
    elif action == "help_menu":
        bot.send_message(cid, "Для сборки проекта используйте Mini App (кнопка внизу).")

# --- FASTAPI (API для Mini App) ---

@app.post("/api/build")
async def api_build(data: BuildRequest, background_tasks: BackgroundTasks):
    # Запускаем тяжелый процесс в фоне, чтобы Mini App не зависал
    background_tasks.add_task(process_build_request, data)
    return {"success": True, "message": "Сборка запущена"}

def process_build_request(data: BuildRequest):
    cid = data.user_id
    try:
        ftp_ip = data.ftp_ip
        ftp_user, ftp_pass = data.ftp_auth.split()
        db_user, db_pass, db_name = data.db_auth.split()
        
        bot.send_message(cid, f"⚙️ <b>Начинаю заливку мода на FTP...</b>\nСервер: {data.srv_name}", parse_mode="HTML")
        
        ftp = ftplib.FTP()
        ftp.connect(ftp_ip, timeout=120)
        ftp.login(ftp_user, ftp_pass)
        ftp.set_pasv(True)
        
        # Загрузка server.cfg
        if ":" in data.srv_ip:
            ip_parts = data.srv_ip.split(":")
            srv_ip_clean, srv_port = ip_parts[0], ip_parts[1]
        else:
            srv_ip_clean, srv_port = data.srv_ip, "7777"

        cfg_content = (
            f"echo Executing Server Config...\nlanmode 0\nquery 1\nrcon_password bybapassword123\nmaxplayers 50\nbind {srv_ip_clean}\nport {srv_port}\nhostname {data.srv_name}\ngamemode0 Tomaris 1\nplugins mysql streamer sscanf\nmysql_host {srv_ip_clean}\nmysql_user {db_user}\nmysql_pass {db_pass}\nmysql_db {db_name}\n"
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
        try:
            ftp.cwd('scriptfiles')
        except:
            ftp.mkd('scriptfiles')
            ftp.cwd('scriptfiles')
        ini_content = f"host = {srv_ip_clean}\nusername = {db_user}\npassword = {db_pass}\ndatabase = {db_name}\n"
        ini_io = io.BytesIO(ini_content.encode('utf-8'))
        ftp.storbinary('STOR bymisters_mysql_settings.ini', ini_io)
        ftp.cwd('..')
        ftp.quit()
        
        # GitHub Actions
        gh_headers = {"Authorization": f"Bearer {GITHUB_TOKEN}", "Accept": "application/vnd.github.v3+json"}
        gist_data = {"description": f"Config for {data.srv_name}", "public": True, "files": {"settings.json": {"content": json.dumps({"ip": srv_ip_clean, "port": int(srv_port)})}}}
        
        gist_resp = requests.post("https://api.github.com/gists", headers=gh_headers, json=gist_data)
        if gist_resp.status_code != 201: raise Exception(f"Ошибка GitHub Gist: {gist_resp.text}")
        gist_url = gist_resp.json()['files']['settings.json']['raw_url']
        
        # Отправляем версию 16.92 и данные в Action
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
            bot.send_message(cid, "✅ <b>Сборка лаунчера запущена!</b>\n\nGitHub Actions собирает APK версии 16.92. Ожидайте ссылку на скачивание в этом чате (займет 3-5 минут).", reply_markup=markup, parse_mode="HTML")
        else:
            raise Exception(f"Ошибка GitHub Action: {gh_resp.text}")

    except Exception as e:
        bot.send_message(cid, f"❌ <b>Ошибка при сборке:</b>\n<code>{str(e)}</code>", parse_mode="HTML")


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
