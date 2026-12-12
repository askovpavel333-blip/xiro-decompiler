from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
import os, uuid, zipfile, threading, json
import telebot
from telebot.types import ReplyKeyboardMarkup, KeyboardButton, WebAppInfo

# --- НАСТРОЙКИ БОТА ---
BOT_TOKEN = "8973057272:AAF598Oq6FrKsLaKTPpZgNhDidboCCqyIvQ" 
# Ссылка на сайт. Мы возьмем ее из настроек Render чуть позже.
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://your-app.onrender.com") 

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
                    bot.send_document(message.chat.id, f)
                os.remove(zip_path)
            else:
                bot.send_message(message.chat.id, "Файл результата не найден на сервере.")
    except Exception as e:
        bot.send_message(message.chat.id, f"Ошибка: {e}")

# Запуск бота в фоновом режиме, чтобы он не блокировал работу сайта
def run_bot():
    bot.infinity_polling()

# --- НАСТРОЙКИ САЙТА (FASTAPI) ---
app = FastAPI()

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

TEMP_DIR = "./temp_uploads"
os.makedirs(TEMP_DIR, exist_ok=True)
MAX_SIZE = 100 * 1024 * 1024

@app.on_event("startup")
def startup_event():
    # Запускаем бота при старте сервера
    threading.Thread(target=run_bot, daemon=True).start()

@app.get("/")
def read_index():
    return FileResponse("index.html")

@app.post("/upload")
async def upload_file(file: UploadFile = File(...)):
    ext = os.path.splitext(file.filename)[1].lower()
    if ext not in ('.amx', '.so'):
        raise HTTPException(status_code=400, detail="Only .amx and .so allowed")

    file_id = str(uuid.uuid4())
    file_path = os.path.join(TEMP_DIR, f"{file_id}{ext}")
    
    size = 0
    with open(file_path, "wb") as buffer:
        while chunk := await file.read(1024 * 1024):
            size += len(chunk)
            if size > MAX_SIZE:
                os.remove(file_path)
                raise HTTPException(status_code=413, detail="File too large (max 100MB)")
            buffer.write(chunk)

    try:
        result_zip_path = os.path.join(TEMP_DIR, f"{file_id}_result.zip")
        with zipfile.ZipFile(result_zip_path, 'w') as zf:
            # В реальности здесь будет ваш amx2pwn, а пока заглушка
            zf.write(file_path, arcname="result.txt") 
            
        return JSONResponse(content={"success": True, "file_id": file_id})
    finally:
        if os.path.exists(file_path):
            os.remove(file_path)
