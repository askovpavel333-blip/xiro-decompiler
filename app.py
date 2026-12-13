from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
import os, uuid, zipfile, threading, json, subprocess, shutil
import telebot
from telebot.types import (ReplyKeyboardMarkup, KeyboardButton, WebAppInfo, 
                           InlineKeyboardMarkup, InlineKeyboardButton)
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

# --- НАСТРОЙКИ БОТА ---
BOT_TOKEN = "8973057272:AAFrtVaf3sOpatMwFyAKsVNgDd4WcGs1uWM" # Вставьте ваш токен!
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com") 

bot = telebot.TeleBot(BOT_TOKEN)
user_states = {}

# --- КЛАВИАТУРЫ ---

# 1. Красивое нижнее меню (Reply) точно как на фото 2
def get_bottom_menu():
    markup = ReplyKeyboardMarkup(resize_keyboard=True, row_width=2)
    btn_webapp = KeyboardButton("Открыть декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL))
    btn_profile = KeyboardButton("👤 Профиль")
    btn_shop = KeyboardButton("🛒 Магазин")
    btn_tools = KeyboardButton("⚙️ Инструменты")
    btn_free = KeyboardButton("🎁 Бесплатный проект")
    btn_roulette = KeyboardButton("🎰 Рулетка")
    btn_support = KeyboardButton("🤔 Поддержка")
    btn_help = KeyboardButton("❓ Как пользоваться")

    markup.add(btn_webapp) # Верхняя кнопка на всю ширину
    markup.add(btn_profile, btn_shop)
    markup.add(btn_tools, btn_free)
    markup.add(btn_roulette, btn_support)
    markup.add(btn_help) # Нижняя кнопка на всю ширину
    return markup

# 2. Меню в сообщении (Inline)
def get_main_menu():
    markup = InlineKeyboardMarkup(row_width=2)
    markup.add(
        InlineKeyboardButton("👤 Профиль", callback_data="menu_profile"),
        InlineKeyboardButton("🛒 Магазин", callback_data="menu_shop"),
        InlineKeyboardButton("⚙️ Инструменты", callback_data="menu_tools"),
        InlineKeyboardButton("🎁 Бесплатный проект", callback_data="menu_free"),
        InlineKeyboardButton("🎰 Рулетка", callback_data="menu_roulette"),
        InlineKeyboardButton("🤔 Поддержка", callback_data="menu_support"),
        InlineKeyboardButton("❓ Как пользоваться", callback_data="menu_help")
    )
    return markup

def get_tools_menu():
    markup = InlineKeyboardMarkup(row_width=1)
    markup.add(
        InlineKeyboardButton("🚀 Открыть Декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL)),
        InlineKeyboardButton("🎮 JNI Compiler", callback_data="tools_jni"),
        InlineKeyboardButton("🐤 FTP · заливка мода", callback_data="dummy"),
        InlineKeyboardButton("📦 MySQL · импорт базы", callback_data="dummy")
    )
    markup.row(
        InlineKeyboardButton("⚡ APK Studio", callback_data="dummy"), 
        InlineKeyboardButton("🔍 Анализ ZIP", callback_data="dummy")
    )
    markup.add(
        InlineKeyboardButton("⭐ Выдать администратора", callback_data="dummy"),
        InlineKeyboardButton("🏠 В главное меню", callback_data="menu_back")
    )
    return markup

def get_jni_ndk_menu():
    markup = InlineKeyboardMarkup(row_width=1)
    markup.add(
        InlineKeyboardButton("🟢 NDK r25c · рекомендую", callback_data="jni_ndk_r25c"),
        InlineKeyboardButton("🟡 NDK r21e · совместимость", callback_data="jni_ndk_r21e"),
        InlineKeyboardButton("🔴 NDK r16b · старые проекты", callback_data="jni_ndk_r16b"),
        InlineKeyboardButton("🏠 В главное меню", callback_data="menu_back")
    )
    return markup

def get_back_menu():
    markup = InlineKeyboardMarkup()
    markup.add(InlineKeyboardButton("🏠 В главное меню", callback_data="menu_back"))
    return markup

# --- ТЕКСТЫ ---
TEXT_PROFILE = (
    "👤 <b>Мой профиль</b> · XIRO ID\n"
    "Уровень <b>MASTER</b> · прогресс 20%\n\n"
    "🏆 <b>Статистика</b>\nСборок JNI: 0 · Файлов обработано: 0"
)
TEXT_TOOLS = (
    "⚙️ <b>Инструменты</b>\n"
    "<i>Установка, настройка и обслуживание проекта</i>\n\n"
    "🚀 <b>Декомпилятор</b> — загружает файлы .amx и .so до 100 МБ.\n"
    "🎮 <b>JNI Compiler</b> — сборка библиотек для Android."
)
TEXT_HELP = (
    "❓ <b>Как пользоваться</b>\n\n"
    "1. Нажмите <b>⚙️ Инструменты</b>.\n"
    "2. Выберите <b>🚀 Открыть Декомпилятор</b>.\n"
    "3. Загрузите файл <b>.amx</b> или <b>.so</b>.\n"
    "4. Скачайте готовый архив."
)

# --- ХЕНДЛЕРЫ БОТА ---

@bot.message_handler(commands=['start'])
def start(message):
    text = (
        "✨ <b>XIRO DECOMPILER</b> — пространство для ваших проектов.\n"
        "<i>От исходников до готового приложения.</i>\n\n"
        "Выберите нужный раздел на клавиатуре ниже или в сообщении."
    )
    # Отправляем приветствие и показываем НИЖНЮЮ клавиатуру (Reply)
    bot.send_message(message.chat.id, text, reply_markup=get_bottom_menu(), parse_mode="HTML")
    # Дополнительно показываем Inline-меню в сообщении
    bot.send_message(message.chat.id, "Главное меню:", reply_markup=get_main_menu())

# Обработка текста с НИЖНИХ кнопок
@bot.message_handler(func=lambda message: message.text == "👤 Профиль")
def msg_profile(message):
    bot.send_message(message.chat.id, TEXT_PROFILE, reply_markup=get_back_menu(), parse_mode="HTML")

@bot.message_handler(func=lambda message: message.text == "⚙️ Инструменты")
def msg_tools(message):
    bot.send_message(message.chat.id, TEXT_TOOLS, reply_markup=get_tools_menu(), parse_mode="HTML")

@bot.message_handler(func=lambda message: message.text == "❓ Как пользоваться")
def msg_help(message):
    bot.send_message(message.chat.id, TEXT_HELP, reply_markup=get_back_menu(), parse_mode="HTML")

@bot.message_handler(func=lambda message: message.text in ["🛒 Магазин", "🎁 Бесплатный проект", "🎰 Рулетка", "🤔 Поддержка"])
def msg_dummy(message):
    bot.send_message(message.chat.id, "Этот раздел находится в разработке 🚧", reply_markup=get_back_menu())

# Обработка Inline-кнопок (из сообщения)
@bot.callback_query_handler(func=lambda call: True)
def handle_query(call):
    if call.data == "menu_back":
        bot.edit_message_text("✨ <b>Главное меню</b>\nВыберите нужный раздел:",
            call.message.chat.id, call.message.message_id, reply_markup=get_main_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)
        user_states.pop(call.from_user.id, None)

    elif call.data == "menu_tools":
        bot.edit_message_text(TEXT_TOOLS, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_tools_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)

    elif call.data == "tools_jni":
        text = (
            "🎮 <b>JNI Compiler</b>\n"
            "<i>Шаг 1 из 2 · версия Android NDK</i>\n\n"
            "Выберите NDK, на которой собирать ваш проект:\n\n"
            "🟢 r25c — современные проекты\n"
            "🟡 r21e — совместимый средний вариант\n"
            "🔴 r16b — старые JNI-проекты\n\n"
            "💡 <b>Не знаете, что выбрать?</b>\nОбычно подходит r25c."
        )
        bot.edit_message_text(text, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_jni_ndk_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)

    elif call.data.startswith("jni_ndk_"):
        ndk_ver = call.data.replace("jni_ndk_", "")
        user_states[call.from_user.id] = {"state": "awaiting_jni_zip", "ndk": ndk_ver}
        bot.edit_message_text(
            f"✅ Выбрана NDK: <b>{ndk_ver}</b>\n\n"
            "📁 <b>Шаг 2 из 2:</b> Отправьте ZIP-архив с исходниками вашего JNI-проекта.\n\n"
            "❗️ <i>Внутри архива должны быть файлы `Android.mk` (в папке `jni/`), либо `CMakeLists.txt`.</i>",
            call.message.chat.id, call.message.message_id, 
            reply_markup=get_back_menu(), parse_mode="HTML"
        )
        bot.answer_callback_query(call.id)

    elif call.data == "menu_profile":
        bot.edit_message_text(TEXT_PROFILE, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_back_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)
        
    elif call.data == "menu_help":
        bot.edit_message_text(TEXT_HELP, call.message.chat.id, call.message.message_id, 
                              reply_markup=get_back_menu(), parse_mode="HTML")
        bot.answer_callback_query(call.id)
    else:
        bot.answer_callback_query(call.id, text="Раздел в разработке 🚧", show_alert=True)

# --- ОБРАБОТКА ZIP-АРХИВА ДЛЯ JNI ---
@bot.message_handler(content_types=['document'])
def handle_jni_document(message):
    user_id = message.from_user.id
    if user_id not in user_states or user_states[user_id].get("state") != "awaiting_jni_zip":
        bot.reply_to(message, "Пожалуйста, выберите «🎮 JNI Compiler» в меню Инструменты, чтобы загрузить файл.")
        return

    doc = message.document
    if not doc.file_name.endswith('.zip'):
        bot.reply_to(message, "❌ Пожалуйста, отправьте файл в формате **.zip**.", parse_mode="Markdown")
        return

    status_msg = bot.reply_to(message, "⏳ Скачиваю архив с исходниками...")

    try:
        file_info = bot.get_file(doc.file_id)
        downloaded = bot.download_file(file_info.file_path)
        temp_dir = f"./temp_jni_{user_id}_{uuid.uuid4().hex[:6]}"
        os.makedirs(temp_dir, exist_ok=True)
        zip_path = os.path.join(temp_dir, "source.zip")
        
        with open(zip_path, "wb") as f:
            f.write(downloaded)

        extract_dir = os.path.join(temp_dir, "src")
        os.makedirs(extract_dir, exist_ok=True)
        with zipfile.ZipFile(zip_path, 'r') as zf:
            zf.extractall(extract_dir)

        bot.edit_message_text("⚙️ Компилирую JNI... (это займет до 30 секунд)", 
                              message.chat.id, status_msg.message_id)

        project_root = extract_dir
        for root, dirs, files in os.walk(extract_dir):
            if "Android.mk" in files or "CMakeLists.txt" in files:
                project_root = root
                break

        ndk_build = "/opt/android-ndk/ndk-build"
        result = subprocess.run([ndk_build], cwd=project_root, capture_output=True, text=True, timeout=120)

        if result.returncode != 0:
            if os.path.exists(os.path.join(project_root, "CMakeLists.txt")):
                bot.edit_message_text("⚠️ ndk-build не сработал, пробую CMake...", message.chat.id, status_msg.message_id)
                build_dir = os.path.join(project_root, "build_out")
                os.makedirs(build_dir, exist_ok=True)
                cmake_cmd = [
                    "cmake", "..",
                    "-DCMAKE_TOOLCHAIN_FILE=/opt/android-ndk/build/cmake/android.toolchain.cmake",
                    "-DANDROID_ABI=arm64-v8a",
                    "-DANDROID_PLATFORM=android-24",
                    "-DCMAKE_BUILD_TYPE=Release"
                ]
                subprocess.run(cmake_cmd, cwd=build_dir, check=True, capture_output=True)
                subprocess.run(["make"], cwd=build_dir, check=True, capture_output=True)
            else:
                raise Exception(f"Ошибка компиляции:\n{result.stderr[-1000:]}")

        so_files = []
        for root, dirs, files in os.walk(project_root):
            for f in files:
                if f.endswith('.so'):
                    so_files.append(os.path.join(root, f))

        if not so_files:
            raise Exception("Компиляция прошла, но .so файлы не найдены.")

        result_zip_path = os.path.join(temp_dir, "jni_result.zip")
        with zipfile.ZipFile(result_zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
            for so_path in so_files:
                arcname = os.path.relpath(so_path, project_root)
                zf.write(so_path, arcname=arcname)

        with open(result_zip_path, 'rb') as f:
            bot.send_document(message.chat.id, f, caption=f"✅ Готово! Скомпилировано под NDK: {user_states[user_id]['ndk']}")
        bot.delete_message(message.chat.id, status_msg.message_id)
        user_states.pop(user_id, None)

    except Exception as e:
        bot.edit_message_text(f"❌ Ошибка: {str(e)}", message.chat.id, status_msg.message_id)
    finally:
        if 'temp_dir' in locals() and os.path.exists(temp_dir):
            shutil.rmtree(temp_dir)

# --- FASTAPI И ЗАПУСК ---
def run_bot():
    bot.infinity_polling()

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
            subprocess.run(["python", "-m", "amx2pwn", file_path, "--utf8"], capture_output=True, text=True, timeout=300)
            pwn_file = file_path.replace('.amx', '.pwn')
            if not os.path.exists(pwn_file): raise Exception("amx2pwn error")
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.write(pwn_file, arcname="decompiled.pwn")
            os.remove(pwn_file)

        elif ext == '.so':
            with open(file_path, "rb") as f: raw_data = f.read()
            strings_text = []
            buf = bytearray()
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
