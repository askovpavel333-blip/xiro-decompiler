from fastapi import FastAPI, File, UploadFile, HTTPException
from fastapi.responses import JSONResponse, FileResponse
from fastapi.middleware.cors import CORSMiddleware
import os, uuid, zipfile, threading, json, subprocess
import telebot
from telebot.types import ReplyKeyboardMarkup, KeyboardButton, WebAppInfo
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

BOT_TOKEN = "8973057272:AAFrtVaf3sOpatMwFyAKsVNgDd4WcGs1uWM" # Убедитесь, что тут новый токен!
WEBAPP_URL = os.environ.get("WEBAPP_URL", "https://xiro-decompiler.onrender.com") 

bot = telebot.TeleBot(BOT_TOKEN)

@bot.message_handler(commands=['start'])
def start(message):
    markup = ReplyKeyboardMarkup(resize_keyboard=True)
    # Для кнопки в чате sendData сработает
    btn = KeyboardButton("Открыть декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL))
    markup.add(btn)
    bot.send_message(message.chat.id, "Нажмите кнопку ниже, чтобы загрузить файл (до 100 МБ):", reply_markup=markup)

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

# НОВЫЙ ЭНДПОИНТ: Скачивание готового архива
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
