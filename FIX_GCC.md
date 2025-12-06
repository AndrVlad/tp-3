# Решение проблемы "gcc: No such file or directory"

## Проблема
В UCRT64 окружении MSYS2 компилятор gcc может быть не установлен или не найден.

## Решение 1: Установка компилятора (рекомендуется)

В терминале MSYS2 UCRT64 выполните:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
pacman -S mingw-w64-ucrt-x86_64-gcc-libs
pacman -S mingw-w64-ucrt-x86_64-flex
pacman -S mingw-w64-ucrt-x86_64-bison
```

Или установите все сразу:
```bash
pacman -S mingw-w64-ucrt-x86_64-toolchain
pacman -S flex bison
```

## Решение 2: Использование полного пути к компилятору

Если компилятор установлен, но не в PATH, найдите его:

```bash
# Найдите gcc
find /ucrt64 -name gcc.exe 2>/dev/null
find /mingw64 -name gcc.exe 2>/dev/null
find /usr -name gcc.exe 2>/dev/null

# Или используйте which (если доступен)
which gcc
```

Затем обновите Makefile, указав полный путь:
```makefile
CC = /ucrt64/bin/gcc
CXX = /ucrt64/bin/g++
```

## Решение 3: Использование другого окружения MSYS2

Попробуйте использовать MINGW64 вместо UCRT64:

1. Откройте MSYS2 MINGW64 терминал (не UCRT64)
2. Установите инструменты:
   ```bash
   pacman -S mingw-w64-x86_64-gcc
   pacman -S flex bison
   ```
3. Перейдите в директорию проекта и соберите

## Решение 4: Проверка PATH

Убедитесь, что компилятор в PATH:

```bash
echo $PATH
# Должен содержать /ucrt64/bin или /mingw64/bin

# Если нет, добавьте:
export PATH="/ucrt64/bin:$PATH"
```

## Проверка установки

После установки проверьте:

```bash
gcc --version
g++ --version
flex --version
bison --version
```

Все команды должны работать без ошибок.

## После установки

Выполните сборку:

```bash
make clean
make all
./tp-3.exe
```

