#include "proclaunch.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <errno.h>
    #include <spawn.h>
    extern char **environ;
#endif

static int wait_child(pl_process *proc, int *exit_code, int nohang) {
#ifdef _WIN32
    if (!proc->handle) return -1;
    
    DWORD result = WaitForSingleObject((HANDLE)proc->handle, nohang ? 0 : INFINITE);
    
    if (result == WAIT_TIMEOUT) return 0; 
    if (result != WAIT_OBJECT_0) return -1; 
    
    DWORD code;
    if (!GetExitCodeProcess((HANDLE)proc->handle, &code)) return -1;
    
    *exit_code = (int)code;
    CloseHandle((HANDLE)proc->handle);
    proc->handle = 0;
    return 1; 
#else
    int status;
    int flags = nohang ? WNOHANG : 0;
    
    while (1) {
        pid_t r = waitpid((pid_t)proc->pid, &status, flags);
        if (r == (pid_t)proc->pid) break;
        if (r == -1 && errno == EINTR) continue;
        return -1; 
    }
    
    if (WIFEXITED(status))
        *exit_code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status))
        *exit_code = 128 + WTERMSIG(status);
    else
        *exit_code = -1;
        
    return 1;
#endif
}

int pl_start(const char *const argv[], pl_process *proc) {
#ifdef _WIN32
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    
    // Сборка командной строки для Windows
    size_t len = 0;
    for (int i = 0; argv[i]; i++) {
        len += strlen(argv[i]) + 4; 
    }
    char *cmd = malloc(len + 1);
    if (!cmd) return -1;
    
    cmd[0] = '\0';
    for (int i = 0; argv[i]; i++) {
        if (i > 0) strcat(cmd, " ");
        strcat(cmd, "\"");
        
        const char *p = argv[i];
        int backslash_count = 0;
        
        while (*p) {
            if (*p == '\\') {
                backslash_count++;
            } else if (*p == '"') {
                for (int j = 0; j < backslash_count * 2 + 1; j++) {
                    strcat(cmd, "\\");
                }
                strcat(cmd, "\\\"");
                backslash_count = 0;
            } else {
                for (int j = 0; j < backslash_count; j++) {
                    strcat(cmd, "\\");
                }
                strncat(cmd, p, 1);
                backslash_count = 0;
            }
            p++;
        }
        
        for (int j = 0; j < backslash_count * 2; j++) {
            strcat(cmd, "\\");
        }
        strcat(cmd, "\"");
    }
    
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        free(cmd);
        return -1;
    }
    
    free(cmd);
    CloseHandle(pi.hThread);
    proc->handle = (intptr_t)pi.hProcess;
    proc->pid = (long)pi.dwProcessId;
    return 0;
#else
    pid_t pid;
    int err = posix_spawnp(&pid, argv[0], NULL, NULL, (char *const *)argv, environ);
    if (err != 0) return -1;
    
    proc->pid = (long)pid;
    proc->handle = 0;
    return 0;
#endif
}

int pl_wait(pl_process *proc, int *exit_code) {
    return wait_child(proc, exit_code, 0);
}

int pl_poll(pl_process *proc, int *exit_code) {
    return wait_child(proc, exit_code, 1);
}
