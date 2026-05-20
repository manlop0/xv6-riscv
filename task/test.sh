#!/bin/bash
set -e

IMG="ext2.img"
MNT="ext2"
TOOL="./ext2_tool"

echo "=== 1. Создание образа и файловой системы ==="

truncate --size 5G $IMG
mkfs.ext2 -F -b 2048 -O ^extents $IMG

echo "=== 2. Монтирование и создание файлов ==="
mkdir -p $MNT
sudo mount -t ext2 $IMG $MNT

sudo chown -R $USER:$USER $MNT

mkdir -p $MNT/dir1/dir2
mkdir -p $MNT/dir3

echo "Some text" > $MNT/dir1/simple.txt

head -c 50K /dev/zero > $MNT/dir1/indirect.bin

truncate --size 4500M $MNT/sparse.bin
echo "Конец разреженного файла" >> $MNT/sparse.bin

echo "=== 3. Сбор inode и контрольных сумм ==="
INODE_DIR=$(stat -c %i $MNT/dir1)
INODE_SIMPLE=$(stat -c %i $MNT/dir1/simple.txt)
INODE_IND=$(stat -c %i $MNT/dir1/indirect.bin)
INODE_SPARSE=$(stat -c %i $MNT/sparse.bin)

HASH_SIMPLE=$(sha512sum $MNT/dir1/simple.txt | awk '{print $1}')
HASH_IND=$(sha512sum $MNT/dir1/indirect.bin | awk '{print $1}')
HASH_SPARSE=$(sha512sum $MNT/sparse.bin | awk '{print $1}')

echo "Размонтирование..."
sudo umount $MNT

echo "=== 4. Тестирование утилит на файл-образе ==="
echo "--> Тест утилиты INFO (файл с косвенной адресацией):"
$TOOL info $IMG $INODE_IND

echo -e "\n--> Тест утилиты CAT (сверка sha512sum):"
TEST_HASH_SIMPLE=$($TOOL cat $IMG $INODE_SIMPLE | sha512sum | awk '{print $1}')
if [ "$HASH_SIMPLE" == "$TEST_HASH_SIMPLE" ]; then 
    echo "[УСПЕХ] Обычный файл совпадает"
else 
    echo "[ОШИБКА] Обычный файл"
fi

TEST_HASH_IND=$($TOOL cat $IMG $INODE_IND | sha512sum | awk '{print $1}')
if [ "$HASH_IND" == "$TEST_HASH_IND" ]; then 
    echo "[УСПЕХ] Файл с косвенной адресацией совпадает"
else 
    echo "[ОШИБКА] Файл с косвенной адресацией"
fi

echo -e "\n--> Тест утилиты LS (чтение каталога dir1):"
$TOOL cat $IMG $INODE_DIR | $TOOL ls

echo -e "\n=== 5. Тестирование на loop-устройстве (losetup) ==="
LOOPDEV=$(sudo losetup -f --show $IMG)

sudo chmod a+r $LOOPDEV

echo "--> Сверка разреженного файла > 4GB через блочное устройство $LOOPDEV:"
TEST_HASH_SPARSE=$($TOOL cat $LOOPDEV $INODE_SPARSE | sha512sum | awk '{print $1}')
if [ "$HASH_SPARSE" == "$TEST_HASH_SPARSE" ]; then 
    echo "[УСПЕХ] Разреженный файл совпадает"
else 
    echo "[ОШИБКА] Разреженный файл"
fi

sudo losetup -d $LOOPDEV

echo "=== Все проверки завершены! ==="