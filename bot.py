import telebot
from telebot.types import MenuButtonWebApp, WebAppInfo, ReplyKeyboardMarkup, KeyboardButton
import os, json

BOT_TOKEN = "8973057272:AAF598Oq6FrKsLaKTPpZgNhDidboCCqyIvQ"
# Ссылку изменим после деплоя на Render
WEBAPP_URL = "https://ВАШ_САЙТ.onrender.com" 

bot = telebot.TeleBot(BOT_TOKEN)

@bot.message_handler(commands=['start'])
def start(message):
    markup = ReplyKeyboardMarkup(resize_keyboard=True)
    btn = KeyboardButton("Открыть декомпилятор", web_app=WebAppInfo(url=WEBAPP_URL))
    markup.add(btn)
    bot.send_message(message.chat.id, "Нажмите кнопку ниже:", reply_markup=markup)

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
    except Exception as e:
        bot.send_message(message.chat.id, f"Ошибка: {e}")

bot.infinity_polling()
