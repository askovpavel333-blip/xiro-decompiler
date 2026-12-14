import telebot
import time
import ftplib
import pymysql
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
from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

# --- НАСТРОЙКИ ---
TOKEN = "8973057272:AAFrtVaf3sOpatMwFyAKsVNgDd4WcGs1uWM" # Токен Telegram-бота
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com")
ADMIN_ID = 6012328853 # Можешь вставить свой числовой ID
ADMIN_USERNAME = "@Xiro_Love"
HOST_USER_ID = "srv-dceru729lscs73erlhjg"
GITHUB_TOKEN = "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" # Токен GitHub (замени, если создал новый!)
GITHUB_REPO = "askovpavel333-blip/xiro-decompiler"
TEMP_DIR = "./temp_uploads"
MAX_SIZE = 100 * 1024 * 1024

# --- ИНИЦИАЛИЗАЦИЯ ---
bot = telebot.TeleBot(TOKEN)
app = FastAPI()
app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])
os.makedirs(TEMP_DIR, exist_ok=True)

# --- МОДЕЛИ ДАННЫХ ---
class FTPCheck(BaseModel):
    ip: str
    login: str
    password: str

class MySQLCheck(BaseModel):
    host: str
    login: str
    password: str
    db_name: str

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

class APKReadyRequest(BaseModel):
    user_id: int
    apk_url: str

# --- БАЗА ДАННЫХ БОТА ---
user_data = {}

def get_user(uid):
    if uid not in user_data:
        user_data[uid] = {}
    return user_data[uid]

def send_with_banner(chat_id, text, markup=None):
    try:
        with open('banner.jpg', 'rb') as photo:
            if markup:
                bot.send_photo(chat_id, photo, caption=text, reply_markup=markup, parse_mode='HTML')
            else:
                bot.send_photo(chat_id, photo, caption=text, parse_mode='HTML')
    except FileNotFoundError:
        if markup:
            bot.send_message(chat_id, text, reply_markup=markup, parse_mode='HTML')
        else:
            bot.send_message(chat_id, text, parse_mode='HTML')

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
    markup.row(
        InlineKeyboardButton("🛠 Создать проект", callback_data="menu_create_project"),
        InlineKeyboardButton("🛒 Магазин", callback_data="systems_store")
    )
    markup.row(
        InlineKeyboardButton("⚙️ Pawn Компилятор", callback_data="pawn_compiler"),
        InlineKeyboardButton("👤 Профиль", callback_data="profile")
    )
    markup.row(
        InlineKeyboardButton("🎰 Слоты", callback_data="roll_dice"),
        InlineKeyboardButton("🪙 Монетка", callback_data="coin_flip"),
        InlineKeyboardButton("🎟 Промо", callback_data="enter_promo")
    )
    markup.row(
        InlineKeyboardButton("ℹ️ Помощь", callback_data="help_menu"),
        InlineKeyboardButton("👨‍💻 Админ", url=f"https://t.me/{ADMIN_USERNAME.replace('@', '')}")
    )
    return markup

# --- БОТ: КОМАНДЫ И ОБРАБОТЧИКИ ---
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

@bot.message_handler(func=lambda msg: msg.text in [
    "🛠 Создать проект", "🛒 Магазин", "⚙️ Pawn Компилятор", 
    "👤 Профиль", "🎰 Слоты", "🪙 Монетка", "🎟 Промо", 
    "ℹ️ Помощь", "👨‍💻 Админ"
])
def handle_reply_buttons(message):
    text = message.text
    cid = message.chat.id
    if text == "🛠 Создать проект":
        callback_handler_dummy(cid, "menu_create_project")
    elif text == "🛒 Магазин":
        callback_handler_dummy(cid, "systems_store")
    elif text == "⚙️ Pawn Компилятор":
        callback_handler_dummy(cid, "pawn_compiler")
    elif text == "👤 Профиль":
        callback_handler_dummy(cid, "profile")
    elif text == "🎰 Слоты":
        bot.send_dice(cid, emoji="🎰")
    elif text == "🪙 Монетка":
        bot.send_message(cid, "🪙 Выпал Орел!")
    elif text == "🎟 Промо":
        bot.send_message(cid, "🎟 Введите промокод:")
        get_user(cid)['state'] = "waiting_promo"
    elif text == "ℹ️ Помощь":
        bot.send_message(cid, "Для сборки используйте кнопку «🚀 Открыть Бесплатный Проект» или Mini App внизу.")
    elif text == "👨‍💻 Админ":
        bot.send_message(cid, f"Связь с админом: {ADMIN_USERNAME}")

def callback_handler_dummy(cid, action):
    if action == "menu_create_project":
        markup = InlineKeyboardMarkup().add(
            InlineKeyboardButton("🚀 Открыть Бесплатный Проект", web_app=WebAppInfo(url=f"{WEBAPP_URL}?tab=build"))
        )
        bot.send_message(
            cid, 
            "🛠 <b>Создание проекта</b>\n\nВсе проекты теперь <b>БЕСПЛАТНЫ</b>!\nЗаполните данные в Mini App для сборки.", 
            reply_markup=markup, 
            parse_mode="HTML"
        )
    elif action == "systems_store":
        markup = InlineKeyboardMarkup()
        markup.add(InlineKeyboardButton("💎 Система VIP (Бесплатно)", callback_data="get_free_vip"))
        markup.add(InlineKeyboardButton("🚘 Система Гаражей (Бесплатно)", callback_data="get_free_garage"))
        bot.send_message(cid, "🛒 <b>Магазин</b>\nВсе скрипты теперь бесплатны!", reply_markup=markup, parse_mode="HTML")
    elif action == "pawn_compiler":
        bot.send_message(cid, "⚙️ <b>Pawn Компилятор</b>\nОтправьте мне файл <code>.pwn</code>.", parse_mode="HTML")
        get_user(cid)['state'] = "waiting_pwn_file"
    elif action == "profile":
        bot.send_message(cid, f"👤 <b>Профиль</b>\nID: <code>{cid}</code>\nСтатус: 🟢 Активен", parse_mode="HTML")

@bot.callback_query_handler(func=lambda call: True)
def callback_inline(call):
    cid = call.message.chat.id
    if call.data == "back_to_main":
        try:
            bot.delete_message(cid, call.message.message_id)
        except Exception:
            pass
        start(call.message)
    elif call.data == "menu_create_project":
        callback_handler_dummy(cid, "menu_create_project")
        bot.answer_callback_query(call.id)
    elif call.data == "systems_store":
        callback_handler_dummy(cid, "systems_store")
        bot.answer_callback_query(call.id)
    elif call.data == "pawn_compiler":
        callback_handler_dummy(cid, "pawn_compiler")
        bot.answer_callback_query(call.id)
    elif call.data == "profile":
        callback_handler_dummy(cid, "profile")
        bot.answer_callback_query(call.id)
    elif call.data == "help_menu":
        callback_handler_dummy(cid, "help_menu")
        bot.answer_callback_query(call.id)
    elif call.data.startswith("get_free_"):
        bot.answer_callback_query(call.id, "✅ Скрипт успешно выдан!", show_alert=True)

# --- FASTAPI (API ДЛЯ MINI APP И GITHUB ACTIONS) ---

@app.post("/api/check_ftp")
async def check_ftp(data: FTPCheck):
    try:
        ftp = ftplib.FTP()
        ftp.connect(data.ip, timeout=5)
        ftp.login(data.login, data.password)
        ftp.quit()
        return {"success": True}
    except Exception as e:
        return {"success": False, "error": str(e)}

@app.post("/api/check_mysql")
async def check_mysql(data: MySQLCheck):
    try:
        conn = pymysql.connect(
            host=data.host,
            user=data.login,
            password=data.password,
            database=data.db_name,
            connect_timeout=5
        )
        conn.close()
        return {"success": True}
    except Exception as e:
        return {"success": False, "error": str(e)}

@app.post("/api/apk_ready")
async def apk_ready(data: APKReadyRequest):
    try:
        markup = InlineKeyboardMarkup()
        markup.add(InlineKeyboardButton("📥 Скачать APK", url=data.apk_url))
        text = (
            "🎉 <b>Ваш проект успешно собран!</b>\n\n"
            "Лаунчер версии <b>16.92</b> готов к установке.\n"
            "Нажмите кнопку ниже, чтобы скачать файл."
        )
        bot.send_message(data.user_id, text, reply_markup=markup, parse_mode="HTML")
        return {"success": True}
    except Exception as e:
        print(f"Ошибка отправки APK: {e}")
        return {"success": False, "error": str(e)}

@app.post("/api/build")
async def api_build(data: BuildRequest):
    threading.Thread(target=process_build_request, args=(data,), daemon=True).start()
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
            srv_ip_clean, srv_port = data.srv_ip.split(":")
        else:
            srv_ip_clean, srv_port = data.srv_ip, "7777"

        cfg_content = (
            f"echo Executing Server Config...\n"
            f"lanmode 0\nquery 1\nrcon_password bybapassword123\nmaxplayers 50\n"
            f"bind {srv_ip_clean}\nport {srv_port}\nhostname {data.srv_name}\n"
            f"gamemode0 Tomaris 1\nplugins mysql streamer sscanf\n"
            f"mysql_host {data.db_host}\nmysql_user {data.db_login}\n"
            f"mysql_pass {data.db_pass}\nmysql_db {data.db_name}\n"
        )
        ftp.storbinary('STOR server.cfg', io.BytesIO(cfg_content.encode('utf-8')))
        
        if os.path.exists("modbyba"):
            for item in os.listdir("modbyba"):
                if item in ["byba.sql", "server.cfg"]:
                    continue
                local_path = os.path.join("modbyba", item)
                if os.path.isfile(local_path):
                    with open(local_path, 'rb') as f:
                        ftp.storbinary(f'STOR {item}', f)
                    
        try:
            ftp.cwd('scriptfiles')
        except Exception:
            ftp.mkd('scriptfiles')
            ftp.cwd('scriptfiles')
        
        ini_content = (
            f"host = {data.db_host}\nusername = {data.db_login}\n"
            f"password = {data.db_pass}\ndatabase = {data.db_name}\n"
        )
        ftp.storbinary('STOR bymisters_mysql_settings.ini', io.BytesIO(ini_content.encode('utf-8')))
        ftp.cwd('..')
        ftp.quit()
        
        bot.send_message(cid, "✅ <b>Мод залит на FTP!</b>\n⏳ Запускаю сборку APK на GitHub...", parse_mode="HTML")
        
        # Создаем Gist с настройками
        gh_headers = {
            "Authorization": f"Bearer {GITHUB_TOKEN}",
            "Accept": "application/vnd.github.v3+json"
        }
        gist_data = {
            "description": f"Config for {data.srv_name}",
            "public": True,
            "files": {
                "settings.json": {
                    "content": json.dumps({
                        "ip": srv_ip_clean,
                        "port": int(srv_port),
                        "theme": data.theme,
                        "money": data.bonus_money,
                        "donate": data.bonus_donate,
                        "level": data.bonus_level,
                        "app_name": data.srv_name,
                        "version": "16.92"
                    })
                }
            }
        }
        
        gist_resp = requests.post("https://api.github.com/gists", headers=gh_headers, json=gist_data)
        if gist_resp.status_code != 201:
            raise Exception(f"Ошибка Gist: {gist_resp.text}")
        gist_url = gist_resp.json()['files']['settings.json']['raw_url']
        
        # Отправляем параметры в build.yml (совпадает с inputs в workflow)
        gh_data = {
            "ref": "main",
            "inputs": {
                "server_name": data.srv_name,
                "chat_id": str(cid),
                "version": "16.92",
                "theme": data.theme,
                "api_link": gist_url
            }
        }
        gh_resp = requests.post(
            f"https://api.github.com/repos/{GITHUB_REPO}/actions/workflows/build.yml/dispatches",
            headers=gh_headers,
            json=gh_data
        )
        
        if gh_resp.status_code == 204:
            markup = InlineKeyboardMarkup().add(InlineKeyboardButton("📄 JSON конфиг", url=gist_url))
            bot.send_message(
                cid, 
                "🎉 <b>Сборка запущена на GitHub!</b>\n\n"
                "APK версии <b>16.92</b> собирается. Через 3–5 минут я пришлю сюда ссылку на скачивание.", 
                reply_markup=markup, 
                parse_mode="HTML"
            )
else:
            raise Exception(f"Ошибка Action ({gh_resp.status_code}): {gh_resp.text}")

    except Exception as e:
        bot.send_message(cid, f"❌ <b>Ошибка при сборке:</b>\n<code>{str(e)}</code>", parse_mode="HTML")

# --- ДЕКОМПИЛЯТОР (.AMX / .SO) ---
@app.get("/")
def read_index():
    return FileResponse("index.html")

@app.get("/download/{file_id}")
def download_file(file_id: str):
    zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
    if os.path.exists(zip_path):
        return FileResponse(zip_path, media_type="application/zip", filename=f"decompiled_{file_id}.zip")
    raise HTTPException(status_code=404, detail="Файл не найден")

@app.post("/upload")
async def upload_file(file: UploadFile = File(...)):
    ext = os.path.splitext(file.filename)[1].lower()
    if ext not in ('.amx', '.so'):
        raise HTTPException(status_code=400, detail="Only .amx and .so allowed")
    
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
            subprocess.run(
                ["python", "-m", "amx2pwn", file_path, "--utf8"],
                capture_output=True, text=True, timeout=300
            )
            pwn_file = file_path.replace('.amx', '.pwn')
            if not os.path.exists(pwn_file):
                raise Exception("amx2pwn error")
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.write(pwn_file, arcname="decompiled.pwn")
            os.remove(pwn_file)

        elif ext == '.so':
            with open(file_path, "rb") as f:
                raw_data = f.read()
            strings_text, buf = [], bytearray()
            for b in raw_data:
                if 32 <= b < 127 or b in (9, 10, 13):
                    buf.append(b)
                else:
                    if len(buf) >= 4:
                        strings_text.append(buf.decode('latin-1'))
                    buf.clear()
            disasm_text = []
            try:
                md = Cs(CS_ARCH_X86, CS_MODE_64)
                for insn in md.disasm(raw_data[:2 * 1024 * 1024], 0x1000):
                    disasm_text.append(f"0x{insn.address:x}:\t{insn.mnemonic}\t{insn.op_str}")
            except Exception:
                pass
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.writestr("strings.txt", "\n".join(strings_text[:50000]).encode('utf-8'))
                zf.writestr("disassembly.asm", "\n".join(disasm_text).encode('utf-8'))

        return JSONResponse(content={"success": True, "file_id": file_id})
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
    finally:
        if os.path.exists(file_path):
            os.remove(file_path)

# --- ЗАПУСК БОТА В ФОНЕ ---
def run_bot():
    print("Бот XIRO DECOMPILER запущен...")
    while True:
        try:
            bot.polling(none_stop=True, timeout=60)
        except Exception as e:
            print(f"Ошибка сети: {e}")
            time.sleep(5)

@app.on_event("startup")
def startup_event():
    threading.Thread(target=run_bot, daemon=True).start()
