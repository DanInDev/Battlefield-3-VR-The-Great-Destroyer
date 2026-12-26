// Runs tools\startwatchtest.ps1 (the start window's watch on Steam and on a newer start, the report's verdict: its checks are listed there) in Windows
// PowerShell as the .bat files run the scripts, and passes its lines on: the exit code is the number of checks failed; a script that didn't finish is a
// failure, no PowerShell a SKIP. From the project's folder. Starts no Steam, no game, no injector.
#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

int main() {
    wchar_t cwd[MAX_PATH] = {};
    GetCurrentDirectoryW(MAX_PATH, cwd);
    const std::wstring script = std::wstring(cwd) + L"\\tools\\startwatchtest.ps1";
    if (GetFileAttributesW(script.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::printf("FAIL w0 no tools\\startwatchtest.ps1 here: run from the project's folder\n1 checks, 1 failed\n");
        return 1;
    }
    const std::wstring command = L"powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" + script + L"\"";
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE readPipe = nullptr, writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0))
        return 1;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = si.hStdError = writePipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> line(command.begin(), command.end());
    line.push_back(0);
    const BOOL started = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(writePipe);
    if (!started) {
        CloseHandle(readPipe);
        std::printf("SKIP w1-w7 Windows PowerShell didn't run (powershell.exe)\n0 checks, 0 failed\n");
        return 0;
    }
    std::string out;
    char buffer[4096];
    DWORD got = 0;
    while (ReadFile(readPipe, buffer, sizeof(buffer), &got, nullptr) && got) {
        out.append(buffer, got);
        std::fwrite(buffer, 1, got, stdout);
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD failed = 1;
    GetExitCodeProcess(pi.hProcess, &failed);
    CloseHandle(pi.hProcess), CloseHandle(pi.hThread), CloseHandle(readPipe);
    if (out.find("\nDONE") == std::string::npos) {
        std::printf("FAIL w0 the checks' script didn't finish (no DONE)\n1 checks, 1 failed\n");
        return failed ? static_cast<int>(failed) : 1;
    }
    return static_cast<int>(failed);
}
