# Руководство разработчика DayPlanner

Краткое техническое описание проекта.  
Автор: Жерлицын Лев, 2026 г.

## 1. Архитектура

- **Model** — `EventModel` (`QAbstractListModel`) хранит события выбранного дня.
- **View** — `QListView`, `DayTimelineWidget`, `QCalendarWidget`.
- **Хранение** — `EventRepository` поверх SQLite.
- **Логика** — `MainWindow`.
- **Фон** — `EventImporter` в `QThread`.
- **Сеть** — `WeatherClient`, `CityResolver`, `NewsClient`.

```text
EventDialog -> MainWindow -> EventModel -> QListView / DayTimelineWidget
                     |             |
                     v             v
              EventRepository -> SQLite
                     ^
                     |
              EventImporter (QThread)
```

## 2. Структура

```text
src/
├── core/       Event, EventRepository, EventImporter,
│               WeatherClient, CityResolver, NewsClient, Logger
├── models/     EventModel
├── widgets/    DayTimelineWidget
└── windows/    MainWindow, EventDialog, NewsDialog
tests/          test_eventrepository.cpp
themes/         light.qss, dark.qss
```

## 3. Сборка

Windows (CMake):

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"
cmake --build build --config Release
```

Linux:

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-base-dev-tools
cmake -S . -B build-linux
cmake --build build-linux -j$(nproc)
```

> Тест в `.vcxproj` не включён — собирается только через CMake.

## 4. Тесты

```powershell
$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;" + $env:PATH
ctest --test-dir build -C Release --output-on-failure
```

Проверяется `EventRepository`: insert, load, update, remove.

## 5. Хранение

`EventRepository` — `QSqlDatabase`, соединение `"dayplanner"`, путь `QStandardPaths::AppDataLocation/dayplanner.db`.

```sql
CREATE TABLE IF NOT EXISTS events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    date TEXT NOT NULL,
    time TEXT NOT NULL,
    description TEXT NOT NULL,
    category TEXT
);
```

Методы: `open`, `loadAll`, `insert`, `update`, `remove`.

## 6. Модель

`EventModel` (`QAbstractListModel`):

- хранит `QVector<Event> m_events` и `QDate m_filterDate`;
- `reload()` — перечитывает из БД и фильтрует по дате;
- `setFilterDate(QDate)` — меняет день;
- `addEvent/updateEvent/removeEvent` — синхронизируют модель и БД;
- `getDatesWithEvents()` — для подсветки календаря.

Роли: `DisplayRole`, `IdRole`, `DateRole`, `TimeRole`, `DescriptionRole`, `CategoryRole`.

## 7. Кастомный виджет

`DayTimelineWidget` рисует шкалу суток в `paintEvent`.

- Высота часа: `(height() - topMargin - bottomMargin) / 24`.
- События — полосы по времени начала.
- Цвет зависит от категории.
- Клик по полосе — сигнал `eventClicked(int row)`.
- Подключён к `dataChanged`, `rowsInserted`, `rowsRemoved`, `modelReset`.
- Тема — через `setDarkTheme(bool)`.

## 8. Многопоточность

`EventImporter` — `QObject`, перенесённый в `QThread` через `moveToThread`.

- Создаётся без родителя.
- `connect(thread, &QThread::finished, importer, &QObject::deleteLater)`.
- Запуск — сигналом `startImportRequest(path)`.
- Прогресс — `progressChanged(int)`.
- Завершение — `finished(int added)`.
- Отмена — потокобезопасный `cancel()` (атомарный флаг).
- При закрытии: `thread->quit(); thread->wait();`.

## 9. Сеть

| Класс | API | Парсинг |
|---|---|---|
| `WeatherClient` | Open-Meteo | `QJsonDocument` |
| `CityResolver` | Nominatim | `QJsonDocument` |
| `NewsClient` | Lenta.ru RSS | `QXmlStreamReader` |

Новости показываются в `NewsDialog` (`QListWidget`, двойной клик → `QDesktopServices::openUrl`).

## 10. Темы

- `themes/light.qss`, `themes/dark.qss` в `DayPlanner.qrc`.
- Загрузка: `qApp->setStyleSheet(QString::fromUtf8(file.readAll()))`.
- Переключение — `MainWindow::toggleTheme()`.
- Обновляются подсветка календаря и `DayTimelineWidget`.

## 11. Логирование и настройки

`Logger` пишет в `log.txt` (`AppDataLocation`): `init`, `log`, `error`.

`QSettings("DayPlanner", "App")` хранит:

- `geometry` — размер/позиция окна;
- `dark` — тема;
- `categories` — список категорий.

## 12. Как добавить поле

Пример — поле «место»:

1. `core/event.h` — `QString place;`.
2. `eventrepository.cpp` — колонка `place TEXT` в схеме, `INSERT/UPDATE/SELECT`.
3. `eventmodel.cpp` — роль `PlaceRole`, вернуть поле в `data()`.
4. `eventdialog.h/.cpp` — `QLineEdit *m_place`, вернуть в `event()`.
5. `mainwindow.cpp` — при необходимости отобразить в списке/шкале.
6. `CMakeLists.txt` / `.vcxproj` — если появились новые файлы.
7. Пересобрать, прогнать тесты.

## 13. Ограничения

- Поиск только по дате через календарь (текстового поиска нет).
- Повторный импорт JSON может создавать дубликаты.
- Погода для неизвестного города — «Погода: —».
- Автосохранение при каждом изменении, без debounce.