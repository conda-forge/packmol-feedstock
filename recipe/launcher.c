/*
 * packmol.exe of Library\bin: runs the executable of the bundle,
 * Library\lib\packmol\bin\packmol.exe, which must stay next to its DLLs (copied to
 * Library\bin, they would clash with the runtime DLLs of other packages).
 * Same arguments, standard streams and exit code; the bundled executable handles Ctrl-C,
 * and dies with the launcher (job object).
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static BOOL WINAPI ignore_ctrl(DWORD type) { (void)type; return TRUE; }

/* the arguments of the command line, after the program name (Windows rules) */
static LPWSTR skip_program_name(LPWSTR cmd) {
    if (*cmd == L'"') {
        cmd++;
        while (*cmd && *cmd != L'"') cmd++;
        if (*cmd == L'"') cmd++;
    } else {
        while (*cmd && *cmd != L' ' && *cmd != L'\t') cmd++;
    }
    return cmd;
}

static void make_inheritable(DWORD which) {
    HANDLE h = GetStdHandle(which);
    if (h != NULL && h != INVALID_HANDLE_VALUE)
        SetHandleInformation(h, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
}

int wmain(void) {
    static wchar_t target[32768];
    DWORD n = GetModuleFileNameW(NULL, target, 32768);
    if (n == 0 || n >= 32768) {
        fwprintf(stderr, L"packmol: cannot find the path of the launcher\n");
        return 1;
    }
    wchar_t *sep = wcsrchr(target, L'\\');
    if (sep == NULL) return 1;
    *sep = L'\0';
    const wchar_t *rel = L"\\..\\lib\\packmol\\bin\\packmol.exe";
    if (wcslen(target) + wcslen(rel) >= 32768) return 1;
    wcscat(target, rel);

    LPWSTR args = skip_program_name(GetCommandLineW());
    size_t len = wcslen(target) + wcslen(args) + 4;
    wchar_t *cmd = (wchar_t *)malloc(len * sizeof(wchar_t));
    if (cmd == NULL) return 1;
    _snwprintf(cmd, len, L"\"%s\"%s", target, args);
    cmd[len - 1] = L'\0';

    make_inheritable(STD_INPUT_HANDLE);
    make_inheritable(STD_OUTPUT_HANDLE);
    make_inheritable(STD_ERROR_HANDLE);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    /* the bundled executable is killed if the launcher is */
    HANDLE job = CreateJobObjectW(NULL, NULL);
    if (job != NULL) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION info;
        ZeroMemory(&info, sizeof(info));
        info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof(info));
    }

    PROCESS_INFORMATION pi;
    if (!CreateProcessW(target, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) {
        fwprintf(stderr, L"packmol: cannot run %s (error %lu)\n", target, GetLastError());
        return 1;
    }
    if (job != NULL) AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);

    /* Ctrl-C reaches both processes: the launcher waits for packmol to finish */
    SetConsoleCtrlHandler(ignore_ctrl, TRUE);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    return (int)code;
}
