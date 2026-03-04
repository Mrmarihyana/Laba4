FROM ubuntu:22.04

# Устанавливаем необходимые пакеты
RUN apt-get update && apt-get install -y \
    build-essential \
    curl \
    net-tools \
    && rm -rf /var/lib/apt/lists/*

# Создаём рабочую директорию
WORKDIR /app

# Копируем исходники
COPY src/ /app/src/
COPY docker-entrypoint.sh /app/

# Собираем программу
RUN cd /app/src && make clean && make

# Делаем скрипт исполняемым
RUN chmod +x /app/docker-entrypoint.sh

# Открываем порт для метрик
EXPOSE 9090

# Используем скрипт как точку входа
ENTRYPOINT ["/app/docker-entrypoint.sh"]
