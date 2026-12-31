import os
import threading
import time
import logging
from fastapi import FastAPI
from fastapi.responses import FileResponse
import telebot
import uvicorn

import buy

logging.basicConfig(level=logging.INFO)
TOKEN = os.environ["BOT_TOKEN"]

bot = telebot.TeleBot(TOKEN, threaded=True)
app = FastAPI()

buy.setup(bot, app)


@app.get("/")
def index():
    return FileResponse("index.html")


def run_bot():
    while True:
        try:
            bot.remove_webhook()
            bot.infinity_polling(timeout=10, long_polling_timeout=5)
        except Exception as e:
            logging.exception("Ошибка Telegram polling (перезапуск через 5 сек): %s", e)
            time.sleep(5)


@app.on_event("startup")
def start_bot_polling():
    threading.Thread(target=run_bot, daemon=True).start()


if __name__ == "__main__":
    port = int(os.environ.get("PORT", "10000"))
    uvicorn.run(app, host="0.0.0.0", port=port)
