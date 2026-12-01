#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <time.h>
#endif

void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000;
    nanosleep(&ts, NULL);
#endif
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // Режим ребёнка
    if (argc >= 4 && strcmp(argv[1], "--child") == 0) {
        sleep_ms(atoi(argv[3]));
        return atoi(argv[2]);
    }

    int all_passed = 1;
    const char *self = argv[0];

    // Test 1
    printf("Test 1: ");
    const char *argv1[] = {self, "--child", "42", "1000", NULL};
    pl_process proc1;
    if (pl_start(argv1, &proc1) != 0) { printf("[FAIL]\n"); all_passed = 0; }
    else {
        int iterations = 0;
        for (int i = 0; i < 10; i++) {
            sleep_ms(100);
            int exit_code;
            if (pl_poll(&proc1, &exit_code) == 1) break;
            iterations++;
        }
        int exit_code;
        pl_wait(&proc1, &exit_code);
        if (iterations > 3 && exit_code == 42) printf("[OK]\n");
        else { printf("[FAIL]\n"); all_passed = 0; }
    }

    // Test 2
    printf("Test 2: ");
    const char *argv2[] = {self, "--child", "7", "300", NULL};
    pl_process proc2;
    if (pl_start(argv2, &proc2) != 0) { printf("[FAIL]\n"); all_passed = 0; }
    else {
        int exit_code;
        pl_wait(&proc2, &exit_code);
        if (exit_code == 7) printf("[OK]\n");
        else { printf("[FAIL]\n"); all_passed = 0; }
    }

    // Test 3
    printf("Test 3: ");
    const char *argv3[] = {"echo", "hello \"big\" world\\", NULL};
    pl_process proc3;
    if (pl_start(argv3, &proc3) != 0) { printf("[FAIL]\n"); all_passed = 0; }
    else {
        int exit_code;
        pl_wait(&proc3, &exit_code);
        printf("[OK] (код=%d)\n", exit_code);
    }

    // Test 4
    printf("Test 4: ");
    const char *argv4[] = {"no_such_program_12345", NULL};
    pl_process proc4;
    if (pl_start(argv4, &proc4) == -1) printf("[OK]\n");
    else { printf("[FAIL]\n"); all_passed = 0; }

    // Test 5
    printf("Test 5: ");
    const char *argv5[] = {self, "--child", "300", "100", NULL};
    pl_process proc5;
    if (pl_start(argv5, &proc5) != 0) { printf("[FAIL]\n"); all_passed = 0; }
    else {
        int exit_code;
        pl_wait(&proc5, &exit_code);
#ifdef _WIN32
        if (exit_code == 300) printf("[OK] (Windows: %d)\n", exit_code);
        else { printf("[FAIL]\n"); all_passed = 0; }
#else
        if (exit_code == 44) printf("[OK] (Linux: %d)\n", exit_code);
        else { printf("[FAIL]\n"); all_passed = 0; }
#endif
    }

    if (all_passed) {
        printf("\nВсе тесты пройдены!\n");
        return 0;
    } else {
        printf("\nНекоторые тесты не пройдены!\n");
        return 1;
    }
}
