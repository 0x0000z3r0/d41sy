#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

BOOL IsAdmin()
{
    BOOL isAdmin = FALSE;
    PSID adminGroup = NULL;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;

    if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup))
    {
        CheckTokenMembership(NULL, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin;
}

void RelaunchAsAdmin()
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);

    SHELLEXECUTEINFOW sei;
    memset(&sei, 0, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.lpVerb = L"runas";
    sei.lpFile = path;
    sei.nShow = SW_NORMAL;

    if (!ShellExecuteExW(&sei))
    {
        printf("[-] failed to elevate privileges. error: %lu\n", GetLastError());
    }
    exit(0);
}

__declspec(noinline) void ProcessUserInput(const char* input)
{
    char buffer[64];

    printf("[*] processing input of %zu bytes...\n", strlen(input));

    // ==============================================================================
    // VULNERABLE LINE:
    // strcpy does not check bounds. If input > 64 bytes, it overwrites the stack.
    // On modern Windows 10, the compiler's /GS flag (Buffer Security Check) catches
    // this corruption and safely terminates the program with a fast-fail error
    // (0xC0000409 - STATUS_STACK_BUFFER_OVERRUN) to prevent privilege escalation.
    // ==============================================================================
    strcpy(buffer, input);

    // SECURE ALTERNATIVE (Comment out the strcpy above and uncomment below to fix):
    // strncpy(buffer, input, sizeof(buffer) - 1);
    // buffer[sizeof(buffer) - 1] = '\0';
    // ==============================================================================

    printf("[+] successfully processed input.\n");
}

int main()
{
    if (!IsAdmin())
    {
        printf("[*] not running as admin. requesting elevation...\n");
        RelaunchAsAdmin();
    }

    printf("[+] running as administrator!\n");

    HANDLE hPipe = CreateNamedPipeW(
        L"\\\\.\\pipe\\d41sy_escalation",
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        1,
        1024,
        1024,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE)
    {
        printf("[-] failed to create named pipe. error: %lu\n", GetLastError());
        return 1;
    }

    printf("[*] waiting for client connection on \\\\.\\pipe\\d41sy_escalation...\n");

    if (ConnectNamedPipe(hPipe, NULL) || GetLastError() == ERROR_PIPE_CONNECTED)
    {
        printf("[+] client connected. reading data...\n");
        char receiveBuffer[1024];
        DWORD bytesRead = 0;

        if (ReadFile(hPipe, receiveBuffer, sizeof(receiveBuffer) - 1, &bytesRead, NULL))
        {
            receiveBuffer[bytesRead] = '\0';
            ProcessUserInput(receiveBuffer);
        }
        else
        {
            printf("[-] failed to read from pipe. error: %lu\n", GetLastError());
        }
    }

    CloseHandle(hPipe);
    printf("[*] press enter to exit...\n");
    getchar();
    return 0;
}
