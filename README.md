
# Laba6_SDTools

[![CI](https://github.com/RomanTolmash0v/Laba6_SDTools/actions/workflows/CICD.yml/badge.svg?branch=main)](https://github.com/RomanTolmash0v/Laba6_SDTools/actions/workflows/CICD.yml)

Лабораторная работа №6 по инструментальным средствам разработки ПО.

## Описание

Программа на C++17 для наложения полупрозрачного водяного знака на несжатые 24-битные BMP-изображения.

## Архитектура

- `ImageBMP` — загрузка, хранение и сохранение BMP.
- `WatermarkProcessor` — смешивание пикселей и позиционирование водяного знака.
- `main.cpp` — интерфейс командной строки и обработка ошибок.

## Алгоритм

Каждый цветовой канал вычисляется по формуле:

`result = original * (1 - alpha) + watermark * alpha`

По умолчанию непрозрачность равна 0.5, водяной знак размещается в правом нижнем углу.

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

## Запуск

```bash
./build/watermark examples/original.bmp examples/watermark.bmp result.bmp
```

## Пример результата

| Исходное изображение | Водяной знак | Результат |
|---|---|---|
| ![Original](examples/original_preview.png) | ![Watermark](examples/watermark_preview.png) | ![Result](examples/expected_preview.png) |

## Тестирование

```bash
ctest --test-dir build --output-on-failure
```

Проверяются чтение и запись BMP, смешивание цветов, позиционирование, обработка ошибок и соответствие результата эталонному изображению.

GitHub Actions автоматически собирает проект и запускает тесты.

## Участники

- @Tepr007 — класс ImageBMP.
- @RomanTolmash0v — алгоритм наложения.
- @scp252arc — интеграция, CMake, CI, тестирование, код-ревью и документация.

## Возможные улучшения

- Поддержка других форматов изображений.
- Настройка прозрачности через аргументы командной строки.
- Графический интерфейс.


## Документация
 - html/index.html
