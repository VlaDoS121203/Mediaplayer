# BomberPlayer

Минималистичный медиаплеер на **Qt 6 / C++17** (QMake). Видео, аудио, изображения.

---

## Возможности

- 🎬 Видео: MP4, MKV, AVI, MOV, WEBM, WMV
- 🎵 Аудио: MP3, WAV, FLAC, OGG
- 🖼️ Изображения и GIF: JPG, JPEG, PNG, GIF, BMP, WEBP
- 🖱️ Перетаскивание файлов прямо в окно
- ⏯️ Клик по видео для паузы/воспроизведения
- ⏪⏩ Перемотка по 5 секунд
- 🖥 Иммерсивный полноэкранный режим (UI скрывается, появляется по движению мыши)
- ⌨️ Горячие клавиши

---

## Управление

### Кнопки в плеере

| Кнопка | Действие |
|--------|----------|
| ⏪ | Назад 5 секунд |
| ⏯ | Воспроизведение / Пауза |
| ⏩ | Вперёд 5 секунд |
| 📁 | Открыть файл |
| ⛶ | Иммерсивный полноэкранный режим |

### Клики

| Где | Что делает |
|-----|------------|
| Клик по видео | Плей / Пауза |
| Двойной клик по видео | Вход / выход из полноэкранного режима |
| Перетащить файл в окно | Открыть |

### Горячие клавиши

| Клавиша | Действие |
|---------|----------|
| `Space` | Плей / Пауза |
| `←` | Назад 5 сек |
| `→` | Вперёд 5 сек |
| `O` | Открыть файл |
| `F` | Полноэкранный режим |
| `Esc` | Выход из полноэкранного режима |

---

## Требования

| Компонент | Версия |
|-----------|--------|
| Qt | 6.x (модули: `Core`, `Gui`, `Widgets`, `Multimedia`, `MultimediaWidgets`) |
| Компилятор | C++17 (MinGW, MSVC, Clang) |
| qmake | идёт в составе Qt |

> Сборка проверена на **Qt 6.11.0 (MinGW 64-bit)** под Windows.

---

## Сборка через терминал (Windows / PowerShell)

### 1. Открой оболочку Qt

Чтобы не настраивать `PATH` руками:

```
Пуск → Qt → Qt 6.11.0 (MinGW 64-bit) → Qt 6.11.0 (MinGW 64-bit)
```

В этой оболочке уже есть `qmake` и нужный компилятор. Если используешь обычный PowerShell — добавь Qt вручную:

```powershell
$env:Path = "C:\Qt\6.11.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:Path"
```

### 2. Перейди в проект

```powershell
cd C:\path\to\BomberPlayer
```

> Где `C:\path\to\BomberPlayer` — папка, куда ты склонировал/распаковал проект. Внутри должен лежать файл `Media.pro`.

### 3. Сгенерируй Makefile

```powershell
qmake Media.pro -config release
```

> Если хочешь debug-сборку — убери `-config release`.

### 4. Собери

```powershell
mingw32-make -j 4
```

> Где `mingw32-make` — для MinGW. Для MSVC замени на `nmake` или `jom`.

Готовый exe (относительно корня проекта):

```
release\BomberPlayer.exe
```

### 5. Запусти

```powershell
.\release\BomberPlayer.exe
```

> ⚠️ Если Qt не в `PATH`, exe запустится, но не найдёт `Qt6Core.dll` и др. Решение: добавь `C:\Qt\6.11.0\mingw_64\bin` в `PATH` или собери дистрибутив через `windeployqt` (см. ниже).

---

## Сборка дистрибутива (опционально)

Чтобы получить папку с exe и всеми зависимостями Qt (можно переносить на другие машины):

```powershell
$env:Path = "C:\Qt\6.11.0\mingw_64\bin;$env:Path"
windeployqt --release release\BomberPlayer.exe
```

После этого рядом с exe появятся `Qt6Core.dll`, `platforms\`, `styles\` и т.д.

---

## Альтернатива: MSVC

В **Developer Command Prompt for VS 2022** (или после `vcvars64.ps1`):

```powershell
cd C:\path\to\BomberPlayer
qmake Media.pro -config release
nmake
# или jom /N
```

---

## Очистка

Удалить артефакты сборки (Makefile, объектники, exe):

```powershell
Remove-Item Makefile, Makefile.Debug, Makefile.Release, .qmake.stash -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force debug, release
```

Или одной командой:

```powershell
Remove-Item -Recurse -Force debug, release, Makefile, Makefile.Debug, Makefile.Release, .qmake.stash
```

---

## Структура проекта

```
BomberPlayer/
├── Media.pro              # QMake-проект
├── main.cpp               # точка входа
├── mainwindow.h           # интерфейс и логика плеера
├── mainwindow.cpp
├── mainwindow.ui          # (не используется, всё в коде)
├── release/               # релизная сборка
├── debug/                 # отладочная сборка
└── build/                 # альтернативный каталог сборки Qt Creator
```

---

## Частые проблемы

| Симптом | Решение |
|---------|---------|
| `qmake: command not found` | Qt не в `PATH`. Открой «Qt 6.x.x (MinGW)» оболочку или добавь вручную |
| `ld.exe: undefined reference to '__imp___p___argc'` | Смешался MinGW от MSYS2 и от Qt. Используй `qmake` из `C:\Qt\6.11.0\mingw_64\bin\`, а `make` из `C:\Qt\Tools\mingw1310_64\bin\` |
| `Qt6Core.dll not found` при запуске | Добавь `C:\Qt\6.11.0\mingw_64\bin` в `PATH` или примени `windeployqt` |
| Видео не воспроизводится | На MinGW некоторые кодеки (особенно H.264) могут отсутствовать. Поставь [K-Lite Codec Pack](https://www.codecguide.com/) или используй VP9/AV1-файлы (WEBM) |
