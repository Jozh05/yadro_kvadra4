# media_files_monitor

`media_files_monitor` — консольное приложение под Linux на C++20, которое периодически обходит указанный каталог, находит мультимедийные файлы и формирует JSON-индекс по категориям:

- `audio`
- `video`
- `images`

Результат может:

- сохраняться в файл `$HOME/.media_files`;
- отдаваться по HTTP через `GET http://localhost:1234/media_files`.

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

Файловый режим:

```bash
./build/media_files_monitor --once
```

HTTP-режим:

```bash
./build-http/media_files_monitor --http
curl http://localhost:1234/media_files
```
