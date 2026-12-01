#define _POSIX_C_SOURCE 200809L   /* для nanosleep в POSIX */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(int ms) { Sleep((DWORD)ms); }
#else
#include <time.h>
static void sleep_ms(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}
#endif

/* Строка для теста 3: hello "big" world\  */
static const char *const TRICKY = "hello \"big\" world\\";

static int g_failed = 0;

static void check(int condition, const char *name)
{
    if (condition) {
        printf("[ OK ] %s\n", name);
    } else {
        printf("[FAIL] %s\n", name);
        g_failed++;
    }
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    /* ---------- режим ребёнка ---------- */
    if (argc >= 4 && strcmp(argv[1], "--child") == 0) {
        sleep_ms(atoi(argv[3]));          /* поработать N мс */
        return atoi(argv[2]);             /* вернуть заданный код */
    }
    if (argc >= 3 && strcmp(argv[1], "--checkarg") == 0) {
        return strcmp(argv[2], TRICKY) == 0 ? 0 : 1;   /* 0 - аргумент пришёл целым */
    }

    /* ---------- режим родителя: сами тесты ---------- */
    const char *self = argv[0];           /* путь к самому себе */
    pl_process p;
    int code;
    int r;

    /* Тест 1: фоновый запуск, ребёнок 1 с, код 42 */
    {
        const char *args[] = { self, "--child", "42", "1000", NULL };
        int iterations = 0;
        int ok = 0;
        code = -1;
        if (pl_start(args, &p) == 0) {
            while ((r = pl_poll(&p, &code)) == 0) {
                iterations++;
                sleep_ms(100);
            }
            ok = (r == 1);
        }
        printf("       (итераций ожидания: %d, код: %d)\n", iterations, code);
        check(ok && iterations > 3 && code == 42, "Тест 1: фоновый запуск, pl_poll, код 42");
    }

    /* Тест 2: pl_wait, код 7 */
    {
        const char *args[] = { self, "--child", "7", "300", NULL };
        code = -1;
        r = pl_start(args, &p);
        if (r == 0) r = pl_wait(&p, &code);
        check(r == 0 && code == 7, "Тест 2: pl_wait возвращает код 7");
    }

    /* Тест 3: аргумент с пробелами и кавычками */
    {
        const char *args[] = { self, "--checkarg", TRICKY, NULL };
        code = -1;
        r = pl_start(args, &p);
        if (r == 0) r = pl_wait(&p, &code);
        check(r == 0 && code == 0, "Тест 3: аргумент hello \"big\" world\\ пришёл без искажений");
    }

    /* Тест 4: несуществующая программа */
    {
        const char *args[] = { "no_such_program_12345", NULL };
        r = pl_start(args, &p);
        check(r == -1, "Тест 4: несуществующая программа -> pl_start вернула -1");
    }

    /* Тест 5: код 300 */
    {
        const char *args[] = { self, "--child", "300", "0", NULL };
        int expected;
#ifdef _WIN32
        expected = 300;
#else
        expected = 300 & 0xFF;            /* 44: на Linux код 8-битный */
#endif
        code = -1;
        r = pl_start(args, &p);
        if (r == 0) r = pl_wait(&p, &code);
        printf("       (получили код: %d, ожидали: %d)\n", code, expected);
        check(r == 0 && code == expected, "Тест 5: код 300 (Linux 44, Windows 300)");
    }

    if (g_failed == 0) printf("\nВсе тесты прошли.\n");
    else               printf("\nПровалено тестов: %d\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}

