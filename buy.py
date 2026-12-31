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

for _v in ("amx", "pwn"):
    PRICES[f"{_v}_upd"] = int(os.environ.get(f"PRICE_{_v.upper()}_UPD_STARS", PRICES[_v]))

SUBS_FILE = "subs.json"
db_lock = threading.Lock()
ORDERS = "/tmp/orders.json"
lock = threading.Lock()


def price_of(o: dict) -> int:
    return PRICES[o["version"] + ("_upd" if o.get("updates") else "")]


def mod_hash() -> str:
    h = hashlib.sha256()
    for path in sorted(glob.glob("modes/**/*", recursive=True)):
        if os.path.isfile(path) and not path.endswith(".md"):
            h.update(path.encode())
            with open(path, "rb") as f:
                h.update(f.read())
    return h.hexdigest()


def load_db(bot):
    """База подписчиков: закреплённый файл в чате админа (диск Render стирается)."""
    if not ADMIN:
        raise RuntimeError("не задан ADMIN_ID")
    pin = bot.get_chat(ADMIN).pinned_message
    if not pin:
        return {"hash": None, "subs": {}}, None
    if not pin.document or pin.document.file_name != SUBS_FILE:
        raise RuntimeError("в чате админа закреплено другое сообщение, открепите его")
    raw = bot.download_file(bot.get_file(pin.document.file_id).file_path)
    return json.loads(raw), pin.message_id


def save_db(bot, db, old_id):
    msg = bot.send_document(
        ADMIN,
        json.dumps(db, ensure_ascii=False).encode(),
        visible_file_name=SUBS_FILE,
        disable_notification=True,
        caption="База подписчиков. Не удаляйте и не открепляйте.",
    )
    bot.pin_chat_message(ADMIN, msg.message_id, disable_notification=True)
    if old_id:
        try:
            bot.unpin_chat_message(ADMIN, old_id)
        except Exception:
            pass


def notify_updates(bot):
    """Если файлы в modes/ изменились, сообщает подписчикам."""
    with db_lock:
        db, old_id = load_db(bot)
        new, old = mod_hash(), db["hash"]
        if new == old:
            return 0
        db["hash"] = new
        save_db(bot, db, old_id)
    if old is None:
        return 0
    sent = 0
    for key, o in list(db["subs"].items()):
        kb = InlineKeyboardMarkup().add(
            InlineKeyboardButton("🔄 Обновить мод", callback_data=f"upd:{o['version']}")
        )
        try:
            bot.send_message(
                o["user"],
                f"🔔 Вышло обновление MOD ULTRA {o['version'].upper()}!",
                reply_markup=kb,
            )
            sent += 1
        except Exception as e:
            print(f"Не доставлено {key}: {e}")
        time.sleep(0.05)
    return sent


def check_init_data(init_data: str) -> int:
    """Возвращает ID пользователя, только если данные подписаны Telegram."""
    if not init_data:
        raise HTTPException(403, "Откройте приложение заново через кнопку в боте")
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
    updates: bool = False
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
    with open(path, "rb") as f:
        text = f.read().decode("cp1251", "replace")
    for key, val in pairs.items():
        line = f"{key}{sep}{val}"
        text, n = re.subn(rf"(?m)^{key}\b[^\r\n]*", lambda m: line, text)
        if not n:
            text = text.rstrip() + "\r\n" + line
    with open(path, "wb") as f:
        f.write(text.encode("cp1251", "replace"))


def build_zip(o: dict, work: str, update: bool = False) -> str:
    src = f"{work}/mod"
    skip = ["*.bak", "*.md", "*.example.ini", ".gitkeep"]
    if update:
        skip += ["*.sql", "server.cfg", "sile_mysql_settings.ini*"]
    if o["version"] != "pwn":
        skip += ["*.pwn", "*.inc", "pawno", "include"]
    shutil.copytree("modes", src, ignore=shutil.ignore_patterns(*skip))
    link = o["site"] or "-"
    set_keys(
        f"{src}/scriptfiles/sile_server_settings.ini",
        {
            "nameserver": o["name"],
            "money": o["money"],
            "donate": o["donate"],
            "lvl": o["level"],
            "site": link,
            "tg": link,
            "vk": link,
        },
    )
    if update:
        return shutil.make_archive(f"{work}/project", "zip", src)
    for path in glob.glob(f"{src}/scriptfiles/sile_mysql_settings.ini*"):
        set_keys(
            path,
            {
                "host": "127.0.0.1",
                "username": "change_me",
                "password": "change_me",
                "database": "change_me",
            },
        )
    set_keys(
        f"{src}/server.cfg",
        {
            "hostname": o["name"],
            "weburl": link,
            "bind": "",
            "port": "7777",
            "rcon_password": secrets.token_hex(8),
            "rcon": "0",
        },
        sep=" ",
    )
    with open(f"{src}/server.cfg", "rb") as f:
        cfg = re.sub(rb"(?m)^bind *\r?\n?", b"", f.read())
    with open(f"{src}/server.cfg", "wb") as f:
        f.write(cfg)
    return shutil.make_archive(f"{work}/project", "zip", src)


def setup(bot, app):
    def say_admin(text):
        if ADMIN:
            try:
                bot.send_message(ADMIN, text)
            except Exception as e:
                print(f"Admin notify error: {e}")

    def fulfil(cid, oid, o, charge):
        try:
            bot.send_message(cid, "⚙️ Готовлю ваш мод...")
            with tempfile.TemporaryDirectory() as work:
                path = build_zip(o, work)
                with open(path, "rb") as f:
                    bot.send_document(
                        cid,
                        f,
                        visible_file_name="project.zip",
                        timeout=300,
                        caption=(
                            "🎉 Ваш мод готов!\n\n1. Залейте файлы на FTP сервера.\n"
                            "2. Импортируйте .sql в пустую базу.\n"
                            "3. Впишите доступы к базе в scriptfiles/sile_mysql_settings.ini.\n"
                            "4. Проверьте port в server.cfg и запустите сервер."
                        ),
                    )
        except Exception as e:
            say_admin(f"Заказ {oid} от {cid} упал: {e}"[:4000])
            try:
                bot.refund_star_payment(cid, charge)
                bot.send_message(cid, "❌ Не получилось отправить мод, звёзды возвращены.")
            except Exception:
                pass
            return
        if o.get("updates"):
            try:
                with db_lock:
                    db, old_id = load_db(bot)
                    db["subs"][f"{cid}:{o['version']}"] = o
                    db["hash"] = db["hash"] or mod_hash()
                    save_db(bot, db, old_id)
                bot.send_message(cid, "🔔 Обновления подключены: напишу, когда выйдет новая версия.")
            except Exception as e:
                say_admin(f"Не сохранил подписку {cid}:{o['version']}: {e}")
                bot.send_message(cid, "Мод выдан, но подписку сохранить не вышло. Напишите админу.")

    @bot.callback_query_handler(func=lambda c: (c.data or "").startswith("upd:"))
    def update_mod(c):
        cid = c.from_user.id
        bot.answer_callback_query(c.id)
        try:
            with db_lock:
                o = load_db(bot)[0]["subs"].get(f"{cid}:{c.data[4:]}")
            if not o:
                bot.send_message(cid, "Подписка на обновления не найдена.")
                return
            with tempfile.TemporaryDirectory() as work:
                with open(build_zip(o, work, update=True), "rb") as f:
                    bot.send_document(
                        cid,
                        f,
                        visible_file_name="update.zip",
                        timeout=300,
                        caption=(
                            "🔄 Обновление. Сделайте копию сервера и замените файлы на FTP. "
                            "База, server.cfg и настройки MySQL не меняются."
                        ),
                    )
        except Exception as e:
            say_admin(f"Обновление для {cid} не отправилось: {e}")
            bot.send_message(cid, "❌ Не получилось отправить обновление, попробуйте позже.")

    def startup_check():
        try:
            n = notify_updates(bot)
            if n:
                say_admin(f"🔔 Уведомление об обновлении получили: {n}")
        except Exception as e:
            print(f"Обновления: {e}")
            say_admin(f"Проверка обновлений не прошла: {e}")

    def _deferred_startup():
        time.sleep(3)
        startup_check()

    try:
        app.add_event_handler(
            "startup",
            lambda: threading.Thread(target=_deferred_startup, daemon=True).start(),
        )
    except Exception:
        threading.Thread(target=_deferred_startup, daemon=True).start()

    @app.get("/api/shop")
    def shop_info():
        return PRICES

    @app.post("/api/buy")
    def buy(data: Order):
        cid = check_init_data(data.init_data)
        o = data.model_dump(exclude={"init_data"})
        o.update(user=cid)
        validate(o)
        if o["updates"]:
            try:
                load_db(bot)
            except Exception as e:
                print(f"Подписки недоступны: {e}")
                raise HTTPException(400, "Обновления сейчас недоступны, напишите админу")
        oid = uuid.uuid4().hex
        orders(lambda d: d.update({oid: o}))
        link = bot.create_invoice_link(
            title=f"MOD ULTRA {o['version'].upper()}",
            description=f"Мод «{o['name']}»",
            payload=oid,
            provider_token="",
            currency="XTR",
            prices=[LabeledPrice("Проект", price_of(o))],
        )
        return {"link": link}

    @bot.pre_checkout_query_handler(func=lambda q: True)
    def pre_checkout(q):
        o = orders().get(q.invoice_payload)
        ok = bool(o) and o["user"] == q.from_user.id and q.total_amount == price_of(o)
        bot.answer_pre_checkout_query(
            q.id, ok, error_message=None if ok else "Заказ устарел, оформите заново"
        )

    @bot.message_handler(content_types=["successful_payment"])
    def paid(m):
        p = m.successful_payment
        o = orders().get(p.invoice_payload)
        if not o:
            bot.refund_star_payment(m.from_user.id, p.telegram_payment_charge_id)
            bot.send_message(
                m.chat.id, "Заказ потерялся при перезапуске, звёзды возвращены. Оформите заново."
            )
            return
        orders(lambda d: d.pop(p.invoice_payload, None))
        threading.Thread(
            target=fulfil,
            daemon=True,
            args=(m.chat.id, p.invoice_payload, o, p.telegram_payment_charge_id),
        ).start()
