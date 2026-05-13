# media_files_monitor

Минимальная версия утилиты: приложение рекурсивно сканирует домашний каталог,
находит мультимедийные файлы и печатает JSON-индекс в stdout.

## Сборка

```bash
cmake -S . -B build
cmake --build build -j
```

## Запуск

```bash
./build/media_files_monitor
```
