# media_files_monitor

`media_files_monitor` — консольное приложение под Linux на C++20, которое периодически обходит указанный каталог, находит мультимедийные файлы и формирует JSON-индекс по категориям:

- `audio`
- `video`
- `images`

Результат может:

- сохраняться в файл `$HOME/.media_files`;
- отдаваться по HTTP через `GET http://localhost:1234/media_files`.

## Основной алгоритм

1. Приложение читает параметры запуска.
2. Определяет каталог для сканирования и интервал обновления.
3. Рекурсивно обходит все вложенные файлы.
4. Определяет категорию файла по расширению.
5. Формирует JSON со списками найденных медиафайлов.
6. В зависимости от режима:
   - записывает JSON в `.media_files`;
   - либо хранит его в памяти и отдает через HTTP.

Пути в JSON сохраняются относительно сканируемого каталога.

## Требования

- Linux
- CMake 3.16+
- компилятор с поддержкой C++20
- POSIX-среда

Базовая сборка не требует сторонних библиотек.
HTTP-режим опционально подключает header-only библиотеку `cpp-httplib` через CMake `FetchContent`.

## Сборка без HTTP

```bash
cmake -S . -B build
cmake --build build -j
```

## Сборка с HTTP-режимом

```bash
cmake -S . -B build-http \
  -DENABLE_HTTP=ON

cmake --build build-http -j
```

## Запуск

### Обычный режим

По умолчанию приложение сканирует домашний каталог и периодически обновляет файл:

```text
$HOME/.media_files
```

Запуск:

```bash
./build/media_files_monitor
```

### Однократное сканирование

```bash
./build/media_files_monitor --once
```

### Сканирование выбранного каталога

```bash
./build/media_files_monitor --dir "$HOME/Downloads"
```

### Настройка интервала обновления

Значение интервала указывается в секундах

```bash
./build/media_files_monitor --interval 10
```

## HTTP-режим

HTTP-режим доступен только в сборке с:

```bash
-DENABLE_HTTP=ON
```

В этом режиме файл `.media_files` не создается. JSON доступен через endpoint:

```bash
curl http://localhost:1234/media_files
```

Запуск:

```bash
./build-http/media_files_monitor --http
```

С другим портом:

```bash
./build-http/media_files_monitor --http --port 8080
```

С другим каталогом и интервалом:

```bash
./build-http/media_files_monitor \
  --http \
  --dir "$HOME/Media" \
  --interval 10 \
  --port 8080
```

HTTP-сервер использует `cpp-httplib`, поэтому сам проект не содержит низкоуровневого ручного разбора HTTP-протокола. Для обозначенных временных ограничений это оптимальный вариант, так как написание собственного качественного http сервера требует бОльших временных затрат.

## Пример JSON

```json
{
  "audio": [
    "Music/track.mp3",
    "Podcasts/episode.wav"
  ],
  "video": [
    "Video/demo.mp4"
  ],
  "images": [
    "Pictures/photo.jpeg",
    "Pictures/logo.png"
  ]
}
```
