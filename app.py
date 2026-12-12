from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
import os, uuid, zipfile, threading, json, subprocess, shutil
import telebot
from telebot.types import ReplyKeyboardMarkup, KeyboardButton, WebAppInfo
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

# --- НАСТРОЙКИ БОТА ---
BOT_TOKEN = "8973057272:AAF598Oq6FrKsLaKTPpZgNhDidboCCqyIvQ" 
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com") 

bot = telebot.TeleBot(BOT_TOKEN)

@bot.message_handler(commands=['start'])
def start(message):
    markup = ReplyKeyboardMarkup(resize_keyboard=True)
    btn = KeyboardButton("Открыть декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL))
    markup.add(btn)
    bot.send_message(message.chat.id, "Нажмите кнопку ниже, чтобы загрузить файл (до 100 МБ):", reply_markup=markup)

@bot.message_handler(content_types=['web_app_data'])
def handle_web_app_data(message):
    try:
        data = json.loads(message.web_app_data.data)
        if data.get('action') == 'done':
            file_id = data.get('file_id')
            zip_path = f"./temp_uploads/{file_id}_result.zip"
            if os.path.exists(zip_path):
                with open(zip_path, 'rb') as f:
                    bot.send_document(message.chat.id, f, caption="Готово!")
                os.remove(zip_path) # Удаляем после отправки
            else:
                bot.send_message(message.chat.id, "Файл результата не найден на сервере.")
    except Exception as e:
        bot.send_message(message.chat.id, f"Ошибка: {e}")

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

# --- ЛОГИКА ДЕКОМПИЛЯЦИИ ---
@app.post("/upload")
async def upload_file(file: UploadFile = File(...)):
    ext = os.path.splitext(file.filename)[1].lower()
    if ext not in ('.amx', '.so'):
        raise HTTPException(status_code=400, detail="Only .amx and .so allowed")

    file_id = str(uuid.uuid4())
    file_path = os.path.join(TEMP_DIR, f"{file_id}{ext}")
    zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
    
    # Сохраняем файл кусками, чтобы не забить память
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
            # ДЕКОМПИЛЯЦИЯ AMX
            try:
                # Запускаем amx2pwn (он установлен через Docker)
                res = subprocess.run(["python", "-m", "amx2pwn", file_path, "--utf8"], capture_output=True, text=True, timeout=120)
                
                pwn_file = file_path.replace('.amx', '.pwn')
                if not os.path.exists(pwn_file):
                    raise Exception(f"amx2pwn не смог создать файл. Ошибка: {res.stderr}")
                
                # Пакуем .pwn в ZIP
                with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                    zf.write(pwn_file, arcname="decompiled.pwn")
                    zf.writestr("README.txt", "Исходный код Pawn (UTF-8).\nСгенерировано amx2pwn.")
                
                # Удаляем временный .pwn
                os.remove(pwn_file)
            except Exception as e:
                raise HTTPException(status_code=500, detail=str(e))

        elif ext == '.so':
            # АНАЛИЗ SO
            with open(file_path, "rb") as f:
                raw_data = f.read()
            
            # 1. Извлекаем строки (простым методом)
            strings_text = []
            buf = bytearray()
            for b in raw_data:
                if 32 <= b < 127 or b in (9, 10, 13):
                    buf.append(b)
                else:
                    if len(buf) >= 4:
                        strings_text.append(buf.decode('latin-1'))
                    buf.clear()
            strings_content = "\n".join(strings_text[:50000]) # Ограничим 50к строк, чтобы не делать файл гигантским

            # 2. Дизассемблируем первые 2 МБ кода (чтобы сервер не упал по памяти)
            disasm_text = []
            try:
                md = Cs(CS_ARCH_X86, CS_MODE_64)
                # Берем только начало файла
                for insn in md.disasm(raw_data[:2*1024*1024], 0x1000):
                    disasm_text.append(f"0x{insn.address:x}:\t{insn.mnemonic}\t{insn.op_str}")
            except Exception as e:
                disasm_text.append(f"Ошибка дизассемблера: {e}")
            disasm_content = "\n".join(disasm_text)

            # Пакуем текстовые файлы в ZIP
            with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
                zf.writestr("strings.txt", strings_content.encode('utf-8'))
                zf.writestr("disassembly.asm", disasm_content.encode('utf-8'))
                zf.writestr("README.txt", "Результат анализа .so\nstrings.txt - читаемый текст\nassembly.asm - ассемблерный код")

        return JSONResponse(content={"success": True, "file_id": file_id})
        
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
    finally:
        # Удаляем исходный загруженный файл
        if os.path.exists(file_path):
            os.remove(file_path)
