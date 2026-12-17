#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/*
FUTURE PLANS:
  void getIndex();                               \
    int findVal();                                 \
    void removeItem();
*/

#define DEFINE_ARRAY_TYPE(T)                                            \
    typedef struct                                                      \
    {                                                                   \
        int size;                                                       \
        int MAX;                                                        \
        T *tail;                                                        \
        T *mem;                                                         \
    } DynamicArray_##T;                                                 \
    DynamicArray_##T *createArray_##T();                                \
    void addItem_##T(DynamicArray_##T *ptr, T item);                    \
    void deleteArray_##T(DynamicArray_##T *ptr);                        \
    DynamicArray_##T *createArray_##T()                                 \
    {                                                                   \
        DynamicArray_##T *result = calloc(1, sizeof(DynamicArray_##T)); \
        result->MAX = 1;                                                \
        result->mem = calloc(1, sizeof(T));                             \
        result->tail = result->mem;                                     \
        return result;                                                  \
    }                                                                   \
    void deleteArray_##T(DynamicArray_##T *ptr)                         \
    {                                                                   \
        free(ptr->mem);                                                 \
        ptr->tail = NULL;                                               \
        ptr->MAX = 0;                                                   \
        ptr->size = 0;                                                  \
        free(ptr);                                                      \
    }                                                                   \
    void addItem_##T(DynamicArray_##T *ptr, T item)                     \
    {                                                                   \
        if (ptr->size == ptr->MAX)                                      \
        {                                                               \
            int *dup = calloc(ptr->MAX * 2, sizeof(T));                 \
            memcpy(dup, ptr->mem, ptr->MAX * sizeof(T));                \
            ptr->tail = dup + ptr->MAX;                                 \
            ptr->MAX *= 2;                                              \
            free(ptr->mem);                                             \
            ptr->mem = dup;                                             \
        }                                                               \
        *(ptr->tail) = item;                                            \
        ptr->tail++;                                                    \
        ptr->size++;                                                    \
    }
#endif