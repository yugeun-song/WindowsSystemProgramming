#include <Windows.h>
#include <process.h>

#include "ErrorHelper.h"

#define GOAL_COUNT_PER_THREAD 3000000

static CRITICAL_SECTION gs_counterLock;
static ULONGLONG gs_sharedData = 0;

static UINT __stdcall RunThread(PVOID param)
{
    UNREFERENCED_PARAMETER(param);

    for (DWORD i = 0; i < GOAL_COUNT_PER_THREAD; ++i)
    {
        EnterCriticalSection(&gs_counterLock);
        ++gs_sharedData;
        LeaveCriticalSection(&gs_counterLock);
    }
    return 0;
}

int main(void)
{
    SYSTEM_INFO systemInfo = { 0 };
    GetSystemInfo(&systemInfo);
    DWORD threadCount = systemInfo.dwNumberOfProcessors;

    if (threadCount > MAXIMUM_WAIT_OBJECTS)
    {
        threadCount = MAXIMUM_WAIT_OBJECTS;
    }

    HANDLE* threads = (HANDLE*)calloc(threadCount, sizeof(*threads));
    if (threads == NULL)
    {
        ULONG dosError = 0;
        _get_doserrno(&dosError);
        HandleErrorAndFail(L"calloc failed for threads", (DWORD)dosError, TRUE);
    }

    DWORD* threadExitCodes = (DWORD*)calloc(threadCount, sizeof(*threadExitCodes));
    if (threadExitCodes == NULL)
    {
        ULONG dosError = 0;
        _get_doserrno(&dosError);
        free(threads);
        threads = NULL;
        HandleErrorAndFail(L"calloc failed for threadExitCodes", (DWORD)dosError, TRUE);
    }

    InitializeCriticalSection(&gs_counterLock);

    for (DWORD i = 0; i < threadCount; ++i)
    {
        threads[i] = (HANDLE)_beginthreadex(NULL, 0, RunThread, NULL, 0, NULL);
        if (threads[i] == NULL)
        {
            ULONG dosError = 0;
            _get_doserrno(&dosError);
            HandleErrorAndFail(L"_beginthreadex failed", (DWORD)dosError, TRUE);
        }
    }

    LOG_INFO(L"Processing...");

    DWORD waitResult = WaitForMultipleObjects(threadCount, threads, TRUE, INFINITE);
    if (waitResult == WAIT_FAILED)
    {
        HandleErrorAndFail(L"WaitForMultipleObjects failed", GetLastError(), FALSE);
    }

    for (DWORD i = 0; i < threadCount; ++i)
    {
        if (GetExitCodeThread(threads[i], &(threadExitCodes[i])) == FALSE)
        {
            HandleErrorAndFail(L"GetExitCodeThread failed", GetLastError(), FALSE);
        }

        if (CloseHandle(threads[i]) == FALSE)
        {
            HandleErrorAndFail(L"CloseHandle failed", GetLastError(), FALSE);
        }
        threads[i] = NULL;
    }

    const ULONGLONG expectedResult = (ULONGLONG)threadCount * (ULONGLONG)GOAL_COUNT_PER_THREAD;
    wprintf(L"Thread Count    : %lu\n"
            L"Expected Result : %llu\n"
            L"Actual Result   : %llu\n",
            threadCount, expectedResult, gs_sharedData);

    if (gs_sharedData == expectedResult)
    {
        wprintf(L"Verification    : SUCCESS\n");
    }
    else
    {
        wprintf(L"Verification    : FAILED\n");
    }

    free(threads);
    threads = NULL;

    free(threadExitCodes);
    threadExitCodes = NULL;

    DeleteCriticalSection(&gs_counterLock);

    return 0;
}
