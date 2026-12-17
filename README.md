# RISC-V Interpreter

## Сборка

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Запуск программы — `./build/riscv-interpreter <файл.elf> [аргументы...]`.

## Тесты

Тест - `группа/имя/порядок-байтов`.

```sh
# Из корня проекта после сборки
ctest --test-dir build -N                              # список тестов
ctest --test-dir build -j8 --output-on-failure         # все 36 тестов
ctest --test-dir build -R '^rv32i/'                    # только группа rv32i
ctest --test-dir build -R 'test_mul'                   # умножение в LE и BE
ctest --test-dir build -R '/be$'                       # все тесты Big Endian
ctest --test-dir build -R '^rv32i/test_add/be$' -V     # один тест с выводом
```