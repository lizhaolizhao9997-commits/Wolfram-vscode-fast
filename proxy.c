/* Wolfram kernel proxy: injects -noinit -nopaclet for 5x faster cold startup */
#include <windows.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
    const char *realWolfram = "D:\\APP\\Mathematica 14..2.1\\wolfram.exe";

    /* Build command line with extra fast-start flags */
    char cmdLine[32768];
    int pos = snprintf(cmdLine, sizeof(cmdLine), "\"%s\" -noinit -nopaclet", realWolfram);
    for (int i = 1; i < argc && pos < (int)sizeof(cmdLine) - 4; i++) {
        pos += snprintf(cmdLine + pos, sizeof(cmdLine) - pos, " \"%s\"", argv[i]);
    }

    STARTUPINFO si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (CreateProcess(NULL, cmdLine, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD exitCode;
        GetExitCodeProcess(pi.hProcess, &exitCode);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return exitCode;
    }

    fprintf(stderr, "FastKernel proxy: failed to launch %s\n", realWolfram);
    return 1;
}
