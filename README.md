# Домашнее задание 04: Проектирование и работа с MongoDB

## Тема

Вариант `#14`: фитнес-трекер.

Предметная модель задания:

- `users`
- `exercises`
- `workouts`

## Что сделано

- API реализовано на `userver`
- MongoDB подключена через `userver::mongo`
- сохранены сценарии варианта 14
- подготовлены Mongo-артефакты задания: схема, сиды, CRUD-запросы, валидация
- Docker Compose поднимает MongoDB и `userver`-сервис

## Стек

- C++20
- userver
- MongoDB 7
- CMake
- Docker Compose

## Структура проекта

```text
homework_4/
├── CMakeLists.txt
├── Dockerfile
├── README.md
├── configs/
│   ├── config_vars.docker.yaml
│   ├── config_vars.yaml
│   ├── dynamic_config_fallback.json
│   └── static_config.yaml
├── data.js
├── docker-compose.yaml
├── openapi.yaml
├── queries.js
├── schema_design.md
├── src/
│   ├── api_types.hpp
│   ├── api_utils.cpp
│   ├── api_utils.hpp
│   ├── fitness_storage.cpp
│   ├── fitness_storage.hpp
│   ├── handlers.cpp
│   ├── handlers.hpp
│   └── main.cpp
└── validation.js
```

## API

### Аутентификация

- `POST /register` - регистрация пользователя
- `POST /token` - получение bearer-токена

`/token` принимает `application/x-www-form-urlencoded`:

```text
username=alexfit&password=password123
```

### Пользователи

- `POST /users`
- `GET /users/search?username=...`
- `GET /users/search?first_name=Jo*&last_name=D*`

### Упражнения

- `POST /exercises`
- `GET /exercises`

### Тренировки

- `POST /users/{user_id}/workouts`
- `POST /users/{user_id}/workouts/{workout_id}/exercises`
- `GET /users/{user_id}/workouts`
- `GET /users/{user_id}/workouts/stats?start_date=2026-04-01&end_date=2026-04-30`

## Защищённые ручки

Для защищённых ручек нужно передавать заголовок:

```text
Authorization: Bearer <token>
```

Защищены:

- создание упражнения
- создание тренировки
- добавление упражнения в тренировку
- история тренировок
- статистика тренировок

## Запуск через Docker

```bash
docker-compose up --build
```

После запуска:

- API: `http://localhost:8080`
- OpenAPI-файл: `http://localhost:8080/openapi.yaml` не раздаётся как отдельная ручка, описание лежит в репозитории в [openapi.yaml](/Users/voros_ykq/Documents/system_design/homework_4/openapi.yaml)
- MongoDB: `mongodb://localhost:27017`

Чтобы остановить стек и удалить volume MongoDB:

```bash
docker-compose down -v
```

## Локальная сборка

Нужен установленный `userver` с компонентами `core` и `mongo`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/fitness-tracker-userver --config configs/static_config.yaml --config_vars configs/config_vars.yaml
```

Для Docker используется [configs/config_vars.docker.yaml](/Users/voros_ykq/Documents/system_design/homework_4/configs/config_vars.docker.yaml), для локального запуска - [configs/config_vars.yaml](/Users/voros_ykq/Documents/system_design/homework_4/configs/config_vars.yaml).

## Конфигурация

Основной статический конфиг: [configs/static_config.yaml](/Users/voros_ykq/Documents/system_design/homework_4/configs/static_config.yaml)

В нём описаны:

- HTTP listener
- компонент `mongo-db`
- task processors
- маршруты всех HTTP-обработчиков

## Mongo-артефакты задания

- [schema_design.md](/Users/voros_ykq/Documents/system_design/homework_4/schema_design.md) - обоснование документной модели
- [data.js](/Users/voros_ykq/Documents/system_design/homework_4/data.js) - тестовые данные
- [queries.js](/Users/voros_ykq/Documents/system_design/homework_4/queries.js) - CRUD-запросы и агрегации
- [validation.js](/Users/voros_ykq/Documents/system_design/homework_4/validation.js) - схема валидации

## Проверка, которую я прогнал

В Docker были успешно проверены:

- `POST /register`
- `POST /token`
- `POST /exercises`
- `GET /exercises`
- `POST /users/{user_id}/workouts`
- `POST /users/{user_id}/workouts/{workout_id}/exercises`
- `GET /users/{user_id}/workouts`
- `GET /users/{user_id}/workouts/stats`

Тестовый сценарий отработал успешно: пользователь зарегистрировался, получил токен, создал упражнение, создал тренировку, добавил упражнение в тренировку и получил корректную статистику.
