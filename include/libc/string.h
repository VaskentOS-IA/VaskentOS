/* VaskentOS v1.7.0 - LibC Standard Strings */
#ifndef VASKENTOS_LIBC_STRING_H
#define VASKENTOS_LIBC_STRING_H

#include <stdint.h>
#include <stddef.h>

// Funciones de Memoria
void* memset(void* dest, int val, size_t len);
void* memcpy(void* dest, const void* src, size_t len);
int memcmp(const void* s1, const void* s2, size_t n);

// Funciones de Cadenas (Strings)
size_t strlen(const char* str);
int strcmp(const char* s1, const char* s2);
char* strcpy(char* dest, const char* src);
void reverse(char* str, int length);
char* itoa(int num, char* str, int base);

#endif
