"""Услуга «Купить проект»: оплата Stars -> мод из modes/ -> zip в чат."""
import glob, hashlib, hmac, json, os, re, secrets, shutil, tempfile, threading, time, uuid
from urllib.parse import parse_qsl

from fastapi import HTTPException
from pydantic import BaseModel
from telebot.types import InlineKeyboardButton, InlineKeyboardMarkup, LabeledPrice

TOKEN = os.environ["BOT_TOKEN"]
PRICE = int(os.environ.get("PRICE_STARS", "600"))
PRICES = {"amx": PRICE, "pwn": int(os.environ.get("PRICE_PWN_STARS", "350"))}
ADMIN = int(os.environ.get("ADMIN_ID", "0"))
ORDERS = "/tmp/orders.json"
lock = threading.Lock()


def check_init_data(init_data: str) -> int:
    """Возвращает ID пользователя, только если данные подписаны Telegram."""
    d = dict(parse_qsl(init_data))
    got = d.pop("hash", "")
    key = hmac.new(b"WebAppData", TOKEN.encode(), hashlib.sha256).digest()
    line = "\n".join(f"{k}={v}" for k, v in sorted(d.items()))
    good = hmac.new(key, line.encode(), hashlib.sha256).hexdigest()
    if not hmac.compare_digest(got, good) or time.time() - int(d.get("auth_date", 0)) > 86400:
        raise HTTPException(403, "Откройте приложение заново через кнопку в боте")
    return json.loads(d["user"])["id"]


class Order(BaseModel):
    init_data: str
    version: str = "amx"
    name: str
    money: int = 0
    donate: int = 0
    level: int = 1
    site: str = ""


def validate(o: dict):
    if o["version"] not in PRICES:
        raise HTTPException(400, "Неизвестная версия мода")
    for k in ("name", "site"):
        if re.search(r'[\\"\'{}<>&%\r\n]', o[k]):
            raise HTTPException(400, "Нельзя использовать кавычки и символы \\ { } < > & %")
        try:
            o[k].encode("cp1251")
        except UnicodeEncodeError:
            raise HTTPException(400, "Без эмодзи и редких символов: SA-MP их не покажет")
    if len(o["site"]) > 29:
        raise HTTPException(400, "Ссылка: не длиннее 29 символов")
    if not 2 <= len(o["name"]) <= 29:
        raise HTTPException(400, "Название: от 2 до 29 символов")
    if not all(0 <= o[k] <= 2_000_000_000 for k in ("money", "donate", "level")):
        raise HTTPException(400, "Неверные бонусы")


def orders(update=None):
    with lock:
        try:
            with open(ORDERS) as f:
                data = json.load(f)
        except (OSError, ValueError):
            data = {}
        if update:
            update(data)
            with open(ORDERS, "w") as f:
                json.dump(data, f)
        return data


def set_keys(path: str, pairs: dict, sep: str = " = "):
    """Меняет значения в ini/cfg, остальные строки не трогает (кодировка cp1251)."""
    with open(path, "rb") as f:
        text = f.read().decode("cp1251", "replace")
    for key, val in pairs.items():
        line = f"{key}{sep}{val}"
        text, n = re.subn(rf"(?m)^{key}\b[^\r\n]*", lambda m: line, text)
        if not n:
            text = text.rstrip() + "\r\n" + line
    with open(path, "wb") as f:
        f.write(text.encode("cp1251", "replace"))


def build_zip(o: dict, work: str) -> str:
    """Копия modes/ с названием и бонусами покупателя, упакованная в zip."""
    src = f"{work}/mod"
    skip = ["*.bak", "*.md", "*.example.ini", ".gitkeep"]
    if o["version"] != "pwn":  # AMX: без исходников и компилятора
        skip += ["*.pwn", "*.inc", "pawno", "include"]
    shutil.copytree("modes", src, ignore=shutil.ignore_patterns(*skip))
    link = o["site"] or "-"
    set_keys(f"{src}/scriptfiles/sile_server_settings.ini", {
        "nameserver": o["name"], "money": o["money"], "donate": o["donate"], "lvl": o["level"],
        "site": link, "tg": link, "vk": link})
    for path in glob.glob(f"{src}/scriptfiles/sile_mysql_settings.ini*"):
        set_keys(path, {"host": "127.0.0.1", "username": "change_me",
                        "password": "change_me", "database": "change_me"})
    set_keys(f"{src}/server.cfg", {
        "hostname": o["name"], "weburl": link, "bind": "", "port": "7777",
        "rcon_password": secrets.token_hex(8), "rcon": "0"}, sep=" ")
    with open(f"{src}/server.cfg", "rb") as f:
        cfg = re.sub(rb"(?m)^bind *\r?\n?", b"", f.read())
    with open(f"{src}/server.cfg", "wb") as f:
        f.write(cfg)
    return shutil.make_archive(f"{work}/project", "zip", src)


def setup(bot, app):
    def say_admin(text):
        if ADMIN:
            bot.send_message(ADMIN, text)

    def fulfil(cid, oid, o, charge):
        try:
            bot.send_message(cid, "⚙️ Готовлю ваш мод...")
            with tempfile.TemporaryDirectory() as work:
                path = build_zip(o, work)
                with open(path, "rb") as f:
                    bot.send_document(cid, f, visible_file_name="project.zip", timeout=300, caption=(
                        "🎉 Ваш мод готов!\n\n1. Залейте файлы на FTP сервера.\n"
                        "2. Импортируйте .sql в пустую базу.\n"
                        "3. Впишите доступы к базе в scriptfiles/sile_mysql_settings.ini.\n"
                        "4. Проверьте port в server.cfg и запустите сервер."))
        except Exception as e:
            say_admin(f"Заказ {oid} от {cid} упал: {e}"[:4000])
            bot.refund_star_payment(cid, charge)
            bot.send_message(cid, "❌ Не получилось отправить мод, звёзды возвращены.")

    @app.get("/api/shop")
    def shop_info():
        return PRICES

    @app.post("/api/buy")
    def buy(data: Order):
        cid = check_init_data(data.init_data)
        o = data.model_dump(exclude={"init_data"})
        o.update(user=cid)
        validate(o)
        oid = uuid.uuid4().hex
        orders(lambda d: d.update({oid: o}))
        link = bot.create_invoice_link(
            title=f"MOD ULTRA {o['version'].upper()}", description=f"Мод «{o['name']}»", payload=oid,
            provider_token="", currency="XTR", prices=[LabeledPrice("Проект", PRICES[o["version"]])])
        return {"link": link}

    @bot.pre_checkout_query_handler(func=lambda q: True)
    def pre_checkout(q):
        o = orders().get(q.invoice_payload)
        ok = bool(o) and o["user"] == q.from_user.id and q.total_amount == PRICES[o["version"]]
        bot.answer_pre_checkout_query(q.id, ok, error_message=None if ok else "Заказ устарел, оформите заново")

    @bot.message_handler(content_types=["successful_payment"])
    def paid(m):
        p = m.successful_payment
        o = orders().get(p.invoice_payload)
        if not o:
            bot.refund_star_payment(m.from_user.id, p.telegram_payment_charge_id)
            bot.send_message(m.chat.id, "Заказ потерялся при перезапуске, звёзды возвращены. Оформите заново.")
            return
        orders(lambda d: d.pop(p.invoice_payload, None))
        threading.Thread(target=fulfil, daemon=True, args=(
            m.chat.id, p.invoice_payload, o, p.telegram_payment_charge_id)).start()
