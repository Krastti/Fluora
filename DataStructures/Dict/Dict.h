#ifndef DATASTRUCTURES_DICT_H
#define DATASTRUCTURES_DICT_H

#include "../../Labs/FirstLab/headers/RedBlackTree.h"
#include "../HashTable/HashTable.h"

// TODO Объединить поиск переменной и проверку возможности изменения.
// TODO Убрать отдельную таблицу для счётчика for.
// TODO Сделать нормальную сводную таблицу для бенчмарков интерпретатора.
//
// Для переключения замените HashTable на RedBlackTree и пересоберите проект
template<typename Key, typename Value>
using Dict = HashTable<Key, Value>;

#endif //DATASTRUCTURES_DICT_H
