#ifndef DATASTRUCTURES_DICT_H
#define DATASTRUCTURES_DICT_H

#include "../../Labs/FirstLab/headers/RedBlackTree.h"
#include "../HashTable/HashTable.h"

// Для переключения замените HashTable на RedBlackTree и пересоберите проект
template<typename Key, typename Value>
using Dict = HashTable<Key, Value>;

#endif //DATASTRUCTURES_DICT_H
