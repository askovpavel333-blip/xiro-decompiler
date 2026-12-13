from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
import os, uuid, zipfile, threading, json, subprocess
import telebot
from telebot.types import (ReplyKeyboardMarkup, KeyboardButton, WebAppInfo, 
                           InlineKeyboardMarkup, InlineKeyboardButton)
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

# --- НАСТРОЙКИ БОТА ---
BOT_TOKEN = "8973057272:AAFrtVaf3sOpatMwFyAKsVNgDd4WcGs1uWM" # Вставьте ваш актуальный токен!
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com") 

bot = telebot.TeleBot(BOT_TOKEN)

# --- КЛАВИАТУРЫ ---
def get_main_menu():
    markup = InlineKeyboardMarkup(row_width=2)
    btn_profile = InlineKeyboardButton("👤 Профиль", callback_data="menu_profile")
    btn_shop = InlineKeyboardButton("🛒 Магазин", callback_data="menu_shop")
    btn_tools = InlineKeyboardButton("⚙️ Инструменты", callback_data="menu_tools")
    btn_free = InlineKeyboardButton("🎁 Бесплатный проект", callback_data="menu_free")
    btn_roulette = InlineKeyboardButton("🎰 Рулетка", callback_data="menu_roulette")
    btn_support = InlineKeyboardButton("🤔 Поддержка", callback_data="menu_support")
    btn_help = InlineKeyboardButton("❓ Как пользоваться", callback_data="menu_help")
    
    markup.add(btn_profile, btn_shop)
    markup.add(btn_tools, btn_free)
    markup.add(btn_roulette, btn_support)
    markup.add(btn_help)
    return markup

def get_tools_menu():
    markup = InlineKeyboardMarkup(row_width=1)
    # Кнопка WebApp для запуска декомпилятора
    btn_webapp = InlineKeyboardButton("🚀 Открыть Декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL))
    btn_back = InlineKeyboardButton("🏠 В главное меню", callback_data="menu_back")
    markup.add(btn_webapp, btn_back)
    return markup

def get_back_menu():
    markup = InlineKeyboardMarkup()
    btn_back = InlineKeyboardButton("🏠 В главное меню", callback_data="menu_back")
    markup.add(btn_back)
    return markup

# --- ХЕНДЛЕРЫ БОТА ---

@bot.message_handler(commands=['start'])
def start(message):
    # Оставляем кнопку внизу для быстрого доступа
    reply_markup = ReplyKeyboardMarkup(resize_keyboard=True)
    reply_markup.add(KeyboardButton("Открыть декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL)))
    
    text = (
        "✨ <b>XIRO DECOMPILER</b> — пространство для ваших проектов.\n"
        "<i>От исходников до готового приложения.</i>\n\n"
        "🎮 <b>Декомпилятор</b> — восстановление кода из .amx и анализ .so.\n"
        "⚙️ <b>Инструменты</b> — загрузка файлов до 100 МБ.\n"
        "🛒 <b>Магазин</b> — готовые проекты и продвижение.\n\n"
        "С чего начнём? Выберите раздел в меню.\n"
        "Впервые здесь? Откройте «Как пользоваться» — поможем разобраться."
    )
    bot.send_message(message.chat.id, text, reply_markup=reply_markup, parse_mode="HTML")
    bot.send_message(message.chat.id, "Выберите раздел:", reply_markup=get_main_menu())

@bot.callback_query_handler(func=lambda call: True)
def handle_query(call):
    if call.data == "menu_back":
        bot.edit_message_text(
            "✨ <b>Главное меню</b>\nВыберите нужный раздел:",
            call.message.chat.id, call.message.message_id, 
            reply_markup=get_main_menu(), parse_mode="HTML"
        )
        bot.answer_callback_query(call.id)
        return

    if call.data == "menu_tools":
        text = (
            "⚙️ <b>Инструменты</b>\n"
            "<i>Установка, настройка и обслуживание проекта</i>\n\n"
            "🚀 <b>Декомпилятор</b> — загружает файлы .amx и .so до 100 МБ, "
            "декомпилирует и возвращает готовый архив.\n\n"
            "Выберите действие ниже:"
        )
        bot.edit_message_text(text, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_tools_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)

    elif call.data == "menu_profile":
        # Заглушка профиля (как на скриншоте)
        text = (
            "👤 <b>Мой профиль</b> · XIRO ID\n"
            f"<code>{call.from_user.id}</code>\n"
            "Уровень <b>MASTER</b> · прогресс до следующего 20%\n\n"
            "👑 <b>Доступ и баланс</b>\n"
            "🟡 Подписка: 🔴 Не активна\n"
            "💸 Игровой баланс: 0 ₽\n\n"
            "📊 <b>Лимиты на сегодня</b>\n"
            "🎮 Декомпиляция: ♾️ безлимитно\n"
            "📁 Файлы: 100 МБ\n\n"
            "🏆 <b>Статистика</b>\n"
            "Сборок всего: 0 · Файлов обработано: 0\n\n"
            "📅 В боте с: сегодня"
        )
        bot.edit_message_text(text, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_back_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)

    elif call.data == "menu_help":
        text = (
            "❓ <b>Как пользоваться</b>\n\n"
            "1. Нажмите <b>⚙️ Инструменты</b> в меню.\n"
            "2. Нажмите <b>🚀 Открыть Декомпилятор</b>.\n"
            "3. Выберите файл <b>.amx</b> или <b>.so</b> (до 100 МБ).\n"
            "4. Дождитесь окончания обработки.\n"
            "5. Нажмите <b>⬇️ Скачать архив</b>, чтобы получить результат."
        )
        bot.edit_message_text(text, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_back_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)
        
    else:
        # Для остальных кнопок (Магазин, Рулетка и т.д.) просто заглушка
        bot.answer_callback_query(call.id, text="Этот раздел находится в разработке 🚧", show_alert=True)

def run_bot():
    bot.infinity_polling()

# --- НАСТРОЙКИ САЙТА (FASTAPI) ---
app = FastAPI()
app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])

TEMP_DIR = "./temp_uploads"
os.makedirs(TEMP_DIR, exist_ok=True)
MAX_SIZE = 100 * 1024 * 1024

@app.on_event("startup")
def startup_event():
    threading.Thread(target=run_bot, daemon=True).start()

@app.get("/")
def read_index():
    return FileResponse("index.html")

@app.get("/download/{file_id}")
def download_file(file_id: str):
    zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
    if os.path.exists(zip_path):
        return FileResponse(zip_path, media_type="application/zip", filename=f"decompiled_{file_id}.zip")
    raise HTTPException(status_code=404, detail="Файл не найден или уже удален")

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
                raise HTTPException(status_code=413, detail="File too large (max 100MB)")
            buffer.write(chunk)

    try:
        if ext == '.amx':
            try:
                subprocess.run(["python", "-m", "amx2pwn", file_path, "--utf8"], capture_output=True, text=True, timeout=300)
                pwn_file = file_path.replace('.amx', '.pwn')
                if not os.path.exists(pwn_file):
                    raise Exception("amx2pwn не смог создать файл.")
                
                with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                    zf.write(pwn_file, arcname="decompiled.pwn")
                os.remove(pwn_file)
            except Exception as e:
                raise HTTPException(status_code=500, detail=str(e))

        elif ext == '.so':
            with open(file_path, "rb") as f:
                raw_data = f.read()
            
            strings_text = []
            buf = bytearray()
            for b in raw_data:
                if 32 <= b < 127 or b in (9, 10, 13):
                    buf.append(b)
                else:
                    if len(buf) >= 4:
                        strings_text.append(buf.decode('latin-1'))
                    buf.clear()
            strings_content = "\n".join(strings_text[:50000])

            disasm_text = []
            try:
                md = Cs(CS_ARCH_X86, CS_MODE_64)
                for insn in md.disasm(raw_data[:2*1024*1024], 0x1000):
                    disasm_text.append(f"0x{insn.address:x}:\t{insn.mnemonic}\t{insn.op_str}")
            except Exception as e:
                disasm_text.append(f"Ошибка: {e}")
            disasm_content = "\n".join(disasm_text)

            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.writestr("strings.txt", strings_content.encode('utf-8'))
                zf.writestr("disassembly.asm", disasm_content.encode('utf-8'))

        return JSONResponse(content={"success": True, "file_id": file_id})
        
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
    finally:
        if os.path.exists(file_path):
            os.remove(file_path)
