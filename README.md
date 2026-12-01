# flowboard

Плавающая канбан-доска: карточки-задачи живут в произвольных зонах, зоны двигаются
и растягиваются по полю доски с привязкой к сетке 20 px, а сама доска прокручивается.
Всё локально в SQLite, плюс синхронизация с личным сервером (сервер — этот же бинарь).

![скриншот](docs/screenshot.png)

## Что умеет

- **Зоны** — плавающие панели: тащить за заголовок или за пустое место внутри зоны,
  размер — за правый нижний угол, цвет и название — двойной или правый клик.
- **Карточки** — короткий список внутри зоны. Клик — окно редактирования
  (название + заметки). Перетаскивание карточки в другую зону меняет зону,
  порядок внутри зоны — по месту броска.
- **«+» в шапке** (или `Ctrl+N`) — новая карточка в активной зоне и сразу её редактор.
- **Скролл доски** — колесо или свайп по пустому месту, со скроллбарами.
- Всё хранится в SQLite (WAL); `id/updated_at/deleted` в каждой записи — чтобы
  синхронизировать несколько устройств.

## Сборка и запуск

Нужен Qt 6.5+ с модулями Quick, QuickControls2, Sql, Network.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/flowboard
```

Данные по умолчанию: `~/.local/share/flowboard/flowboard.db` (`--db <path>` меняет).

## Установка из .deb

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
(cd build && cpack -G DEB)
sudo apt install ./build/packages/flowboard_0.1.0_amd64.deb
```

Что кладётся в систему:

| путь | что |
| --- | --- |
| `/usr/bin/flowboard` | само приложение (GUI по умолчанию, `--serve`/`--sync`/`--dump` — CLI) |
| `/usr/share/applications/flowboard.desktop` | пункт меню «flowboard» |
| `/usr/share/applications/flowboard-server.desktop` | запуск локального сервера синка в терминале |
| `/usr/share/icons/hicolor/scalable/apps/flowboard.svg` | иконка |
| `/usr/share/doc/flowboard/` | README и AGENTS |

Зависимости: слинкованные библиотеки Qt6 считает `dpkg-shlibdeps` при сборке (имена
пакетов — из дистрибутива сборки), а QML-модули и SQL-драйвер, которые он не видит,
перечислены явно в `CMakeLists.txt`. Поэтому .deb рассчитан на тот же или более новый
Debian/Ubuntu; на системе без `dpkg-shlibdeps` собирается TGZ-архив.
Удаление: `sudo apt remove flowboard` (доска в `~/.local/share/flowboard` остаётся).

## Управление

| что | как |
| --- | --- |
| новая карточка | `+` в шапке, `Ctrl+N` |
| новая зона | `+ зона` в шапке |
| редактировать карточку | клик по карточке |
| удалить карточку | «Удалить» в её окне |
| переставить/перенести карточку | тащить карточку (в т.ч. в другую зону) |
| двигать зону | тащить за заголовок или за пустое место внутри зоны |
| размер зоны | правый нижний угол |
| название/цвет/удаление зоны | двойной клик или правый клик по зоне |
| скролл доски | колесо или свайп по пустому месту |
| прокрутка внутри зоны | колесо |

При перетаскивании курсор меняется на «хватающую» руку, зоны встают по сетке 20 px
(шаг задаётся `Board::kGridStep`). Доска не бесконечная: её размер — габариты зон плюс
поле, дальше — обычная прокрутка со скроллбарами.

## Сервер и синхронизация

```bash
./build/flowboard --serve --db ~/flowboard-server.db --port 8770 --token <секрет>
```

В приложении: `⚙` → адрес (`http://host:8770`) и токен → «Сохранить».
Дальше — автосинк раз в 15 с и сразу после правок; отдельных кнопок ручной
синхронизации нет.

API (JSON, заголовок `X-Flow-Token`, если токен задан):

| метод | путь | смысл |
| --- | --- | --- |
| GET | `/api/health` | `{status, name, seq}` |
| GET | `/api/changes?since=<seq>` | всё, что сервер менял после `seq` |
| POST | `/api/changes` | `{zones:[...], cards:[...]}` → применено, вернулись актуальные записи |

Семантика:

- **last-write-wins по `updated_at`** (мс). Сервер и клиент применяют запись только
  если она не старее локальной; иначе возвращают свою версию — так стороны сходятся.
- **удаление — tombstone** (`deleted: true`), иначе удаление не доедет до других устройств.
- `seq` — серверный монотонный счётчик, клиент хранит последний полученный и тянет
  только дельту; локальные правки помечаются `dirty` и уходят в push.

Встроенный сервер — временное решение для личного использования: HTTP без TLS,
рассчитан на доверенную сеть (Tailscale/VPN/локальная сеть).

## Архитектура

```
src/core/   Entities, Store (SQLite), ZoneModel/CardModel/CardFilterModel, Board
src/net/    HttpServer (свой мини-HTTP), ApiServer (REST), SyncClient (pull/push)
src/main.cpp режимы: GUI по умолчанию, --serve, --sync, --dump, --add-card/--add-zone
qml/        Qt Quick UI: Main, BoardView, ZoneView, CardView, диалоги, Theme
tests/      tst_store (Qt Test) и sync_roundtrip.py (сервер ↔ клиент)
```

`src/core` и `src/net` не зависят от QtQuick — тот же код пойдёт в Android-приложение
(Qt for Android) и в сервер. QML-слой знает о ядре только через `board`/`sync`.

CLI-режимы заодно дают headless-работу с доской:

```bash
./build/flowboard --db board.db --dump
./build/flowboard --db board.db --add-card "позвонить в банк" --zone-id <id>
./build/flowboard --db board.db --sync --server http://127.0.0.1:8770 --token secret
```

## Тесты

```bash
cd build && ctest --output-on-failure
```

- `tst_store` — хранилище, LWW, tombstone, перестановка карточек, удаление зоны.
- `sync_roundtrip.py` — поднимает сервер, гоняет pull/push и проверяет LWW.

## Дальше

- Android-клиент из того же `qml/` + `core` (Qt for Android), затем мобильная вёрстка зон.
- Сервер: TLS или жизнь только за реверс-прокси, история изменений вместо LWW.
- Undo, системный трей, автозапуск сервера.

## Лицензия

MIT, см. [LICENSE](LICENSE).
