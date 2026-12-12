/*
 * Copyright (c) 2026 Souldbminer
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stddef.h>
#include <stdint.h>
#include "cpu0_rt.h"

void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    if ((((uintptr_t)d | (uintptr_t)s) & 3u) == 0)
    {
        unsigned int *dw = (unsigned int *)d;
        const unsigned int *sw = (const unsigned int *)s;
        for (size_t w = n >> 2; w; w--)
            *dw++ = *sw++;
        d = (unsigned char *)dw;
        s = (const unsigned char *)sw;
        n &= 3u;
    }

    while (n--)
        *d++ = *s++;
    return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || n == 0)
        return dst;
    if (d < s)
    {
        while (n--)
            *d++ = *s++;
    }
    else
    {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return dst;
}

void *memset(void *dst, int c, size_t n)
{
    unsigned char *d = dst;
    while (n--)
        *d++ = (unsigned char)c;
    return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

size_t strlen(const char *s)
{
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++)
    {
        if (*a != *b)
            return (unsigned char)*a - (unsigned char)*b;
        if (!*a)
            break;
    }
    return 0;
}

char *strcpy(char *dst, const char *src)
{
    char *d = dst;
    while ((*d++ = *src++))
        ;
    return dst;
}

char *strncpy(char *dst, const char *src, size_t n)
{
    char *d = dst;
    while (n && (*d = *src))
    {
        d++;
        src++;
        n--;
    }
    while (n--)
        *d++ = 0;
    return dst;
}

char *strchr(const char *s, int c)
{
    for (;; s++)
    {
        if (*s == (char)c)
            return (char *)s;
        if (!*s)
            return NULL;
    }
}

void irq_disable_cpu_irq_exceptions(void)
{
    __asm__ volatile("cpsid if" ::: "memory");
}

void irq_enable_cpu_irq_exceptions(void)
{
    __asm__ volatile("cpsie if" ::: "memory");
}

void __assert_func(const char *file, int line, const char *func, const char *expr)
{
    (void)file;
    (void)line;
    (void)func;
    (void)expr;
    log_str("cpu0: assertion failed\n");
    for (;;)
        __asm__ volatile("wfe");
}

static int _digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return 99;
}

static int _lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

char *itoa(int value, char *str, int base)
{
    char tmp[34];
    int i = 0;
    int neg = (base == 10 && value < 0);
    unsigned int u = neg ? (unsigned int)(-value) : (unsigned int)value;

    do
    {
        unsigned int d = u % (unsigned int)base;
        tmp[i++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        u /= (unsigned int)base;
    } while (u);

    int k = 0;
    if (neg)
        str[k++] = '-';
    while (i)
        str[k++] = tmp[--i];
    str[k] = 0;
    return str;
}

void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *))
{
    unsigned char *b = base;
    unsigned char tmp[64];
    /* Insertion sort. Only used on small tables. */
    for (size_t i = 1; i < n; i++)
    {
        for (size_t j = i; j > 0 && cmp(b + (j - 1) * size, b + j * size) > 0; j--)
        {
            unsigned char *a = b + (j - 1) * size;
            unsigned char *c = b + j * size;
            size_t left = size;
            while (left)
            {
                size_t chunk = left < sizeof(tmp) ? left : sizeof(tmp);
                for (size_t k = 0; k < chunk; k++)
                {
                    tmp[k] = a[k];
                    a[k] = c[k];
                    c[k] = tmp[k];
                }
                a += chunk;
                c += chunk;
                left -= chunk;
            }
        }
    }
}

int strcasecmp(const char *a, const char *b)
{
    while (*a && _lower((unsigned char)*a) == _lower((unsigned char)*b))
    {
        a++;
        b++;
    }
    return _lower((unsigned char)*a) - _lower((unsigned char)*b);
}

char *strcat(char *dst, const char *src)
{
    char *d = dst;
    while (*d)
        d++;
    while ((*d++ = *src++))
        ;
    return dst;
}

char *strrchr(const char *s, int c)
{
    const char *last = NULL;
    do
    {
        if (*s == (char)c)
            last = s;
    } while (*s++);
    return (char *)last;
}

char *strstr(const char *hay, const char *needle)
{
    if (!*needle)
        return (char *)hay;
    for (; *hay; hay++)
    {
        const char *h = hay, *n = needle;
        while (*h && *n && *h == *n)
        {
            h++;
            n++;
        }
        if (!*n)
            return (char *)hay;
    }
    return NULL;
}

unsigned long strtoul(const char *s, char **end, int base)
{
    const char *p = s;
    unsigned long v = 0;
    int neg = 0;

    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
        p++;
    if (*p == '+' || *p == '-')
        neg = (*p++ == '-');
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
        p += 2;
        base = 16;
    }
    else if (base == 0)
        base = (p[0] == '0') ? 8 : 10;

    const char *first = p;
    while (_digit(*p) < base)
    {
        v = v * (unsigned long)base + (unsigned long)_digit(*p);
        p++;
    }
    if (end)
        *end = (char *)(p == first ? s : p);
    return neg ? (unsigned long)(-(long)v) : v;
}
