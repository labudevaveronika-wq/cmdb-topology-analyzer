# CMDB & Network Topology Impact Analyzer

Система учета конфигурационных единиц (CMDB) и анализа топологии сетевых зависимостей с поддержкой REST API и визуализацией через Graphviz.

## Возможности
- Управление серверами и связями с сохранением в PostgreSQL.
- Поиск узлов по IP за O(1), аудит входящих/исходящих связей и изолированных узлов.
- Расчет зоны риска (Impact Analysis) через BFS за O(V + E) с защитой от циклов.
- Выявление единых точек отказа (SPOF) и ведение журнала аудита.
- Импорт и экспорт данных в формате JSON.
- REST API с авторизацией по Bearer-токену.
- Визуализация топологии (`topology.png`) через Graphviz.

## Стек технологий
- **Язык:** C++17
- **Сборка:** CMake
- **СУБД:** PostgreSQL (`libpqxx`)
- **Библиотеки:** `nlohmann/json`, `cpp-httplib`
- **Визуализация:** Graphviz

## Структура проекта

- `CMakeLists.txt` — сборка проекта и тестов (CTest).
- `data/sample_topology.json` — пример конфигурации сети.
- `sql/init.sql` — схема базы данных PostgreSQL.
- `include/` — заголовочные файлы модулей.
- `src/` — исходный код и консольное меню (`main.cpp`).
- `tests/` — юнит-тесты.

## База данных PostgreSQL

- `configuration_items` — серверы (id, name, type, IP, port, status).
- `dependencies` — связи между серверами с каскадным удалением.
- `api_tokens` — токены доступа для REST API.
- `audit_log` — журнал событий.

## Установка (Ubuntu / WSL)

1. Установка зависимостей:
```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config postgresql libpqxx-dev nlohmann-json3-dev libcpp-httplib-dev graphviz
```

2. Настройка базы данных:
```bash
sudo service postgresql start
sudo -u postgres psql -c "CREATE USER cmdb_user WITH PASSWORD 'cmdb_pass';"
sudo -u postgres psql -c "CREATE DATABASE cmdb_db OWNER cmdb_user;"
PGPASSWORD=cmdb_pass psql -h 127.0.0.1 -p 5434 -U cmdb_user -d cmdb_db -f sql/init.sql
```

3. Сборка и запуск:
```bash
mkdir -p build && cd build
cmake .. && make
ctest --output-on-failure
./cmdb_app
```

## REST API примеры

Заголовок: `Authorization: Bearer secret-cmdb-token-2026`

- Получить топологию:
```bash
curl -H "Authorization: Bearer secret-cmdb-token-2026" http://localhost:8080/api/v1/topology
```
- Связи узла по IP:
```bash
curl -H "Authorization: Bearer secret-cmdb-token-2026" http://localhost:8080/api/v1/nodes/10.0.1.11
```
- Расчет зоны риска:
```bash
curl -H "Authorization: Bearer secret-cmdb-token-2026" http://localhost:8080/api/v1/impact/10.0.2.5
```