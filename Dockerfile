FROM python:3.12-slim

# Устанавливаем системные зависимости и утилиты для скачивания NDK
RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    build-essential \
    wget \
    unzip \
    cmake \
    make \
    && rm -rf /var/lib/apt/lists/*

# Скачиваем и распаковываем Android NDK (версия r25c)
ENV ANDROID_NDK_HOME=/opt/android-ndk
ENV PATH=$PATH:/opt/android-ndk
RUN wget -q https://dl.google.com/android/repository/android-ndk-r25c-linux.zip -O /tmp/ndk.zip \
    && unzip -q /tmp/ndk.zip -d /opt/ \
    && mv /opt/android-ndk-r25c /opt/android-ndk \
    && rm /tmp/ndk.zip

WORKDIR /app

COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY . .

EXPOSE 10000

CMD ["uvicorn", "app:app", "--host", "0.0.0.0", "--port", "10000"]
