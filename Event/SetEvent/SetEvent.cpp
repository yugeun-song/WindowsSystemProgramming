#include <Windows.h>
#include <process.h>

#include "ErrorHelper.h"

static UINT __stdcall RunThread(PVOID param)
{
    HANDLE waitEvent = (HANDLE)param;
    UINT exitCode = 0;
    DWORD waitResult = WaitForSingleObject(waitEvent, INFINITE);

    if (waitResult == WAIT_FAILED)
    {
        HandleErrorAndFail(L"WaitForSingleObject failed", GetLastError(), FALSE);
    }

    LOG_INFO(L"Worker thread signal turned on!");
    Sleep(1000);
    LOG_INFO(L"Worker thread exit!");

    return exitCode;
}

int main(void)
{
    HANDLE event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (event == NULL)
    {
        HandleErrorAndFail(L"CreateEventW failed", GetLastError(), FALSE);
    }

    LOG_INFO(L"Creating Thread...");
    HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, RunThread, event, 0, NULL);
    if (thread == NULL)
    {
        ULONG dosError = 0;
        _get_doserrno(&dosError);
        HandleErrorAndFail(L"_beginthreadex failed", (DWORD)dosError, TRUE);
    }

    Sleep(1000);

    LOG_INFO(L"Sending Event...");
    if (SetEvent(event) == FALSE)
    {
        HandleErrorAndFail(L"SetEvent failed", GetLastError(), FALSE);
    }

    DWORD waitResult = WaitForSingleObject(thread, INFINITE);
    if (waitResult == WAIT_FAILED)
    {
        HandleErrorAndFail(L"WaitForSingleObject failed", GetLastError(), FALSE);
    }

    DWORD threadExitCode = 0;
    if (GetExitCodeThread(thread, &threadExitCode) == FALSE)
    {
        HandleErrorAndFail(L"GetExitCodeThread failed", GetLastError(), FALSE);
    }

    if (CloseHandle(thread) == FALSE)
    {
        HandleErrorAndFail(L"CloseHandle failed", GetLastError(), FALSE);
    }
    thread = NULL;

    if (CloseHandle(event) == FALSE)
    {
        HandleErrorAndFail(L"CloseHandle failed", GetLastError(), FALSE);
    }
    event = NULL;

    LOG_INFO(L"Main Thread finished!");

    return 0;
}
