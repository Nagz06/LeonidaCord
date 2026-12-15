#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "doctor_script.h"
#include "presence_settings.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>

namespace {

int startupError(const char* message) {
    std::cerr << message << "\nPress Enter to close.\n";
    std::string input;
    std::getline(std::cin, input);
    return 1;
}

int printSettings(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        std::error_code error;
        const bool exists = std::filesystem::exists(path, error);
        std::cout << "cover\noff\n" << (exists || error
            ? "Could not read leonidacord.ini."
            : "leonidacord.ini is missing. Run Repair to create it with defaults.") << '\n';
        return 0;
    }
    file.close();

    std::ostringstream warnings;
    const auto settings = leonidacord::readPresenceSettings(path, warnings);
    std::cout << (settings.artworkKey.empty() ? "off" : settings.artworkKey) << '\n'
              << (settings.gameplayText ? "on" : "off") << '\n'
              << warnings.str();
    return 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    std::wstring executable(32768, L'\0');
    const auto length = GetModuleFileNameW(nullptr, executable.data(),
                                           static_cast<DWORD>(executable.size()));
    if (length == 0 || length >= executable.size()) {
        return startupError("Could not find the doctor's Vodka folder.");
    }
    executable.resize(length);
    const auto vodkaDirectory = std::filesystem::path(executable).parent_path().parent_path();
    if (argc == 2 && std::wstring_view(argv[1]) == L"--settings") {
        return printSettings(vodkaDirectory / "leonidacord.ini");
    }

    std::wstring systemDirectory(MAX_PATH, L'\0');
    const auto systemLength = GetSystemDirectoryW(systemDirectory.data(), MAX_PATH);
    if (systemLength == 0 || systemLength >= systemDirectory.size()) {
        return startupError("Could not find Windows PowerShell.");
    }
    systemDirectory.resize(systemLength);
    const auto powershell = std::filesystem::path(systemDirectory) /
        L"WindowsPowerShell\\v1.0\\powershell.exe";

    std::wstring script(std::size(doctorScript), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, doctorScript, -1, script.data(),
                           static_cast<int>(script.size())) == 0 ||
        !SetEnvironmentVariableW(L"LEONIDACORD_DOCTOR_SCRIPT", script.c_str()) ||
        !SetEnvironmentVariableW(L"LEONIDACORD_DOCTOR_VODKA", vodkaDirectory.c_str())) {
        return startupError("Could not prepare LeonidaCord Doctor.");
    }

    std::wstring command = L"\"" + powershell.native() +
        L"\" -NoLogo -NoProfile -ExecutionPolicy Bypass "
        L"-Command \"& ([scriptblock]::Create($env:LEONIDACORD_DOCTOR_SCRIPT))\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(powershell.c_str(), command.data(), nullptr, nullptr, TRUE, 0,
                        nullptr, nullptr, &startup, &process)) {
        return startupError("Could not start Windows PowerShell.");
    }

    CloseHandle(process.hThread);
    DWORD status = 1;
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0) {
        GetExitCodeProcess(process.hProcess, &status);
    }
    CloseHandle(process.hProcess);
    return static_cast<int>(status);
}
