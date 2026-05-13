# media_files_monitor

`media_files_monitor` — консольное приложение под Linux на C++20,
которое периодически сканирует каталог и записывает JSON-индекс
мультимедийных файлов в `$HOME/.media_files`.

## Сборка

```bash
cmake -S . -B build
cmake --build build -j
```

## Запуск

```bash
./build/media_files_monitor
```

Однократный проход:

```bash
./build/media_files_monitor --once
```

Сканирование другого каталога и интервал в секундах:

```bash
./build/media_files_monitor \
  --dir "$HOME/Media" \
  --interval 10
```
