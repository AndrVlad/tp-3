#!/bin/bash

echo "=== Сборка проекта ==="
make clean
make all

if [ $? -ne 0 ]; then
    echo "Ошибка сборки!"
    exit 1
fi

echo ""
echo "=== Запуск программы ==="
./tp-3.exe

echo ""
echo "=== Проверка результата ==="
if [ -f "example.secd" ]; then
    echo "Файл example.secd создан успешно"
    echo "Содержимое:"
    cat example.secd
else
    echo "Файл example.secd не создан"
fi

