import telebot
import time
import ftplib
import pymysql
import requests
import io
import json
import os
import threading
import uuid
import logging
import uvicorn
import buy

from telebot.types import (
    InlineKeyboardMarkup, InlineKeyboardButton,
    ReplyKeyboardMarkup, KeyboardButton, WebAppInfo
)
from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel

logging.basicConfig(level=logging.INFO)

TOKEN = os.environ["BOT_TOKEN"]
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com").rstrip("/")
ADMIN_USERNAME = "@Xiro_Love"
HOST_USER_ID = "srv-dceru729lscs73erlhjg"
GITHUB_TOKEN = os.environ.get("GITHUB_TOKEN", "")
GITHUB_REPO = "askovpavel333-blip/xiro-decompiler"

bot = telebot.TeleBot(TOKEN, threaded=True)
app = FastAPI()
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"]
)

buy.setup(bot, app)


def buy_url() -> str:
    # ?v=2 сбрасывает кэш старого index.html в Telegram WebView
    return f"{WEBAPP_URL}?tab=buy&v=2"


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
    user_id: int = 0
    init_data: str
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


user_data = {}


def get_user(uid):
    if uid not in user_data:
        user_data[uid] = {}
    return user_data[uid]


def send_with_banner(chat_id, text, markup=None):
    try:
        with open("banner.jpg", "rb") as photo:
            if markup:
                bot.send_photo(chat_id, photo, caption=text, reply_markup=markup, parse_mode="HTML")
            else:
                bot.send_photo(chat_id, photo, caption=text, parse_mode="HTML")
    except FileNotFoundError:
        if markup:
            bot.send_message(chat_id, text, reply_markup=markup, parse_mode="HTML")
        else:
            bot.send_message(chat_id, text, parse_mode="HTML")


def get_main_keyboard():
    markup = ReplyKeyboardMarkup(resize_keyboard=True)
    markup.add(KeyboardButton("💎 Купить проект"))
    markup.add(KeyboardButton("🛒 Магазин"))
    markup.add(KeyboardButton("⚙️ Pawn Компилятор"), KeyboardButton("👤 Профиль"))
    markup.add(KeyboardButton("🎰 Слоты"), KeyboardButton("🪙 Монетка"), KeyboardButton("🎟 Промо"))
    markup.add(KeyboardButton("ℹ️ Помощь"), KeyboardButton("👨‍💻 Админ"))
    return markup


def get_main_inline():
    markup = InlineKeyboardMarkup()
    markup.row(InlineKeyboardButton("💎 Купить проект", web_app=WebAppInfo(url=buy_url())))
    markup.row(InlineKeyboardButton("🛒 Магазин", callback_data="systems_store"))
    markup.row(
        InlineKeyboardButton("⚙️ Pawn Компилятор", callback_data="pawn_compiler"),
        InlineKeyboardButton("👤 Профиль", callback_data="profile"),
    )
    markup.row(
        InlineKeyboardButton("🎰 Слоты", callback_data="roll_dice"),
        InlineKeyboardButton("🪙 Монетка", callback_data="coin_flip"),
        InlineKeyboardButton("🎟 Промо", callback_data="enter_promo"),
    )
    markup.row(
        InlineKeyboardButton("ℹ️ Помощь", callback_data="help_menu"),
        InlineKeyboardButton("👨‍💻 Админ", url=f"https://t.me/{ADMIN_USERNAME.replace('@', '')}"),
    )
    return markup


@bot.message_handler(commands=["start", "help"])
def start(message):
    cid = message.chat.id
    get_user(cid)["username"] = getattr(message.from_user, "username", None)
    text = (
        "⚡️ <b>XIRO SHOP</b> ⚡️\n\n"
        "🚀 <i>Купите готовый MOD ULTRA прямо в Mini App.</i>\n\n"
        "👇 <b>Выберите действие ниже:</b>"
    )
    send_with_banner(cid, text, get_main_inline())
    bot.send_message(cid, "Управление доступно по кнопкам внизу 👇", reply_markup=get_main_keyboard())


@bot.message_handler(func=lambda msg: msg.text in [
    "💎 Купить проект",
    "🛠 Создать проект", "🛒 Магазин", "⚙️ Pawn Компилятор",
    "👤 Профиль", "🎰 Слоты", "🪙 Монетка", "🎟 Промо",
    "ℹ️ Помощь", "👨‍💻 Админ",
])
def handle_reply_buttons(message):
    text = message.text
    cid = message.chat.id

    if text == "💎 Купить проект":
        kb = InlineKeyboardMarkup().add(
            InlineKeyboardButton("Открыть магазин", web_app=WebAppInfo(url=buy_url()))
        )
        bot.send_message(cid, "💎 Готовый мод с вашим названием", reply_markup=kb)
    elif text in ("🛠 Создать проект", "🛒 Магазин"):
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
        get_user(cid)["state"] = "waiting_promo"
    elif text == "ℹ️ Помощь":
        bot.send_message(cid, "Нажмите «🛒 Магазин», выберите версию мода и оплатите звёздами.")
    elif text == "👨‍💻 Админ":
        bot.send_message(cid, f"Связь с админом: {ADMIN_USERNAME}")


def callback_handler_dummy(cid, action):
    if action in ("menu_create_project", "systems_store"):
        kb = InlineKeyboardMarkup().add(
            InlineKeyboardButton("MOD ULTRA 2027", web_app=WebAppInfo(url=buy_url()))
        )
        bot.send_message(cid, "🛒 <b>Магазин</b>", reply_markup=kb, parse_mode="HTML")
    elif action == "pawn_compiler":
        bot.send_message(
            cid,
            "⚙️ <b>Pawn Компилятор</b>\nОтправьте мне файл <code>.pwn</code>.",
            parse_mode="HTML"
        )
        get_user(cid)["state"] = "waiting_pwn_file"
    elif action == "profile":
        bot.send_message(
            cid,
            f"👤 <b>Профиль</b>\nID: <code>{cid}</code>\nСтатус: 🟢 Активен",
            parse_mode="HTML"
        )


@bot.callback_query_handler(func=lambda call: True)
def callback_inline(call):
    cid = call.message.chat.id
    if call.data == "back_to_main":
        try:
            bot.delete_message(cid, call.message.message_id)
        except Exception:
            pass
        start(call.message)
    elif call.data in ("menu_create_project", "systems_store", "pawn_compiler", "profile", "help_menu"):
        callback_handler_dummy(cid, call.data)
    bot.answer_callback_query(call.id)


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
            host=data.host, user=data.login, password=data.password,
            database=data.db_name, connect_timeout=5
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
        bot.send_message(
            data.user_id,
            "🎉 <b>Ваш проект успешно собран!</b>\n\n"
            "Лаунчер версии <b>16.92</b> готов.\n"
            "Нажмите кнопку ниже для скачивания.",
            reply_markup=markup, parse_mode="HTML"
        )
        return {"success": True}
    except Exception as e:
        print(f"Ошибка отправки APK: {e}")
        return {"success": False, "error": str(e)}


@app.post("/api/build")
async def api_build(data: BuildRequest):
    uid = buy.check_init_data(data.init_data)
    data.user_id = uid
    threading.Thread(target=process_build_request, args=(data,), daemon=True).start()
    return {"success": True}


def process_build_request(data: BuildRequest):
    cid = data.user_id
    try:
        bot.send_message(
            cid,
            f"⚙️ <b>Подключение к FTP...</b>\nСервер: {data.srv_name}",
            parse_mode="HTML"
        )

        ftp = ftplib.FTP()
        ftp.connect(data.ftp_ip, timeout=120)
        ftp.login(data.ftp_login, data.ftp_pass)
        ftp.set_pasv(True)

        if ":" in data.srv_ip:
            srv_ip_clean, srv_port = data.srv_ip.split(":", 1)
        else:
            srv_ip_clean, srv_port = data.srv_ip, "7777"

        cfg_content = (
            f"echo Executing Server Config...\nlanmode 0\nquery 1\n"
            f"rcon_password bybapassword123\nmaxplayers 50\n"
            f"bind {srv_ip_clean}\nport {srv_port}\nhostname {data.srv_name}\n"
            f"gamemode0 Tomaris 1\nplugins mysql streamer sscanf\n"
            f"mysql_host {data.db_host}\nmysql_user {data.db_login}\n"
            f"mysql_pass {data.db_pass}\nmysql_db {data.db_name}\n"
        )
        ftp.storbinary("STOR server.cfg", io.BytesIO(cfg_content.encode("utf-8")))

        if os.path.exists("modbyba"):
            for item in os.listdir("modbyba"):
                if item in ["byba.sql", "server.cfg"]:
                    continue
                local_path = os.path.join("modbyba", item)
                if os.path.isfile(local_path):
                    with open(local_path, "rb") as f:
                        ftp.storbinary(f"STOR {item}", f)

        try:
            ftp.cwd("scriptfiles")
        except Exception:
            ftp.mkd("scriptfiles")
            ftp.cwd("scriptfiles")

        ini_content = (
            f"host = {data.db_host}\nusername = {data.db_login}\n"
            f"password = {data.db_pass}\ndatabase = {data.db_name}\n"
        )
        ftp.storbinary(
            "STOR bymisters_mysql_settings.ini",
            io.BytesIO(ini_content.encode("utf-8"))
        )
        ftp.cwd("..")
        ftp.quit()

        bot.send_message(
            cid,
            "✅ <b>Мод залит на FTP!</b>\n⏳ Запускаю сборку APK на GitHub...",
            parse_mode="HTML"
        )

        gh_headers = {
            "Authorization": f"Bearer {GITHUB_TOKEN}",
            "Accept": "application/vnd.github.v3+json",
        }

        servers_list = [{
            "name": data.srv_name,
            "hostname": data.srv_name,
            "title": data.srv_name,
            "ip": srv_ip_clean,
            "address": srv_ip_clean,
            "host": srv_ip_clean,
            "port": int(srv_port),
        }]

        gist_data = {
            "description": f"Config for {data.srv_name}",
            "public": True,
            "files": {
                "servers.json": {
                    "content": json.dumps(servers_list, ensure_ascii=False)
                },
                "settings.json": {
                    "content": json.dumps({
                        "ip": srv_ip_clean, "port": int(srv_port),
                        "theme": data.theme, "money": data.bonus_money,
                        "donate": data.bonus_donate, "level": data.bonus_level,
                        "app_name": data.srv_name, "version": "16.92",
                    }, ensure_ascii=False)
                },
            },
        }

        gist_resp = requests.post("https://api.github.com/gists", headers=gh_headers, json=gist_data)
        if gist_resp.status_code != 201:
            raise Exception(f"Ошибка Gist: {gist_resp.text}")
        servers_url = gist_resp.json()["files"]["servers.json"]["raw_url"]

        gh_data = {
            "ref": "main",
            "inputs": {
                "server_name": data.srv_name,
                "chat_id": str(cid),
                "version": "16.92",
                "srv_ip": f"{srv_ip_clean}:{srv_port}",
                "theme": data.theme,
                "api_link": servers_url,
            },
        }
        gh_resp = requests.post(
            f"https://api.github.com/repos/{GITHUB_REPO}/actions/workflows/build.yml/dispatches",
            headers=gh_headers, json=gh_data
        )

        if gh_resp.status_code == 204:
            markup = InlineKeyboardMarkup().add(
                InlineKeyboardButton("📄 servers.json", url=servers_url)
            )
            bot.send_message(
                cid,
                "🎉 <b>Сборка запущена на GitHub!</b>\n\n"
                "APK версии <b>16.92</b> собирается. Через 1–2 минуты пришлю ссылку на скачивание.",
                reply_markup=markup, parse_mode="HTML"
            )
        else:
            raise Exception(f"Ошибка Action ({gh_resp.status_code}): {gh_resp.text}")

    except Exception as e:
        bot.send_message(
            cid,
            f"❌ <b>Ошибка при сборке:</b>\n<code>{str(e)}</code>",
            parse_mode="HTML"
        )


@app.get("/")
def read_index():
    return FileResponse(
        "index.html",
        headers={
            "Cache-Control": "no-store, no-cache, must-revalidate, max-age=0",
            "Pragma": "no-cache",
            "Expires": "0",
        },
    )


def run_bot():
    while True:
        try:
            bot.remove_webhook()
            bot.infinity_polling(timeout=10, long_polling_timeout=5)
        except Exception as e:
            logging.exception("Ошибка Telegram polling (перезапуск через 5 сек): %s", e)
            time.sleep(5)


@app.on_event("startup")
def startup_event():
    threading.Thread(target=run_bot, daemon=True).start()


if __name__ == "__main__":
    port = int(os.environ.get("PORT", "10000"))
    uvicorn.run(app, host="0.0.0.0", port=port)
