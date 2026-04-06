#include <stdio.h>
#include "include/record.h"
#include "include/file_handler.h"
#include "include/sort.h"
#include "include/binary_search.h"
#include "include/optimal_tree.h"

#define MAX_SONGS 200

int main()
{
    Song songs[MAX_SONGS];
    Song *ptrs[MAX_SONGS];

    printf("=== ТЕСТ ВСЕХ АЛГОРИТМОВ ===\n\n");

    // 1. ЗАГРУЗКА БАЗЫ
    const char *db_path = "../../data/music_db.dat";
    int count = load_database(db_path, songs, MAX_SONGS);
    if (count <= 0)
    {
        printf("ОШИБКА: не удалось загрузить базу!\n");
        return 1;
    }
    printf("✓ 1. База загружена — %d песен\n\n", count);

    // Подготовка массива указателей (нужен для сортировки, поиска и дерева)
    for (int i = 0; i < count; i++)
    {
        ptrs[i] = &songs[i];
    }

    // 2. СОРТИРОВКА
    quick_sort_by_title_asc(ptrs, 0, count - 1);
    printf("✓ 2. Сортировка по названию (title asc) выполнена\n");

    printf("Первые 5 песен после сортировки:\n");
    for (int i = 0; i < 5 && i < count; i++)
    {
        printf("   %d. %s — %s\n", i + 1, ptrs[i]->author, ptrs[i]->song);
    }
    printf("\n");

    // 3. БИНАРНЫЙ ПОИСК
    const char *queries[] = {"Bohemian Rhapsody", "Let It Be", "Hotel California", "Shape of You"};
    printf("✓ 3. Бинарный поиск:\n");
    for (int i = 0; i < 4; i++)
    {
        int idx = binary_search_by_title(ptrs, count, queries[i]);
        if (idx != -1)
        {
            printf("   ✓ Найдено: %s — %s (индекс %d)\n",
                   ptrs[idx]->author, ptrs[idx]->song, idx);
        }
        else
        {
            printf("   → \"%s\" не найдено\n", queries[i]);
        }
    }
    printf("\n");

    // 4. ДЕРЕВО ОПТИМАЛЬНОГО ПОИСКА
    ResultSongTreeNode *root = build_optimal_song_tree(ptrs, count);
    printf("✓ 4. Дерево оптимального поиска построено\n");

    // Тест поиска через дерево
    printf("Поиск через дерево оптимального поиска:\n");
    for (int i = 0; i < 4; i++)
    {
        Song *found = search_in_optimal_song_tree(root, queries[i]);
        if (found)
        {
            printf("   ✓ %s — %s\n", found->author, found->song);
        }
        else
        {
            printf("   → \"%s\" не найдено через дерево\n", queries[i]);
        }
    }

    // Освобождение дерева
    free_optimal_song_tree(root);

    printf("\n=== ВСЕ АЛГОРИТМЫ ОТРАБОТАЛИ УСПЕШНО ===\n");
    printf("\n=== ПОЛНОЕ СОДЕРЖИМОЕ БИНАРНОГО ФАЙЛА (с обложками) ===\n\n");

    printf("%-3s  %-30s  %-40s  %-30s  %-15s  %s\n",
           "№", "Автор", "Песня", "Альбом", "Жанр", "Путь к обложке");
    printf("------------------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++)
    {
        printf("%-3d  %-30s  %-40s  %-30s  %-15s  %s\n",
               i + 1,
               songs[i].author,
               songs[i].song,
               songs[i].album,
               songs[i].genre,
               songs[i].image_path[0] ? songs[i].image_path : "(нет обложки)");
    }

    printf("------------------------------------------------------------------------------------------------------------\n");
    printf("Всего записей: %d\n", count);
    return 0;
}