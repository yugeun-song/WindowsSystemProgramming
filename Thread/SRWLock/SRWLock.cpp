#include <Windows.h>
#include <process.h>
#include <stdio.h>

#include "ErrorHelper.h"

static SRWLOCK gs_dataLock;
static ULONGLONG gs_sharedData = 0;
static const DWORD gs_writeGoalCount = 1000000;
static const DWORD gs_readGoalCount = 500000;
static volatile ULONGLONG gs_readSink = 0;

static UINT __stdcall RunWriterThread(PVOID param)
{
    UNREFERENCED_PARAMETER(param);

    for (DWORD i = 0; i < gs_writeGoalCount; ++i)
    {
        AcquireSRWLockExclusive(&gs_dataLock);
        ++gs_sharedData;
        ReleaseSRWLockExclusive(&gs_dataLock);
    }

    return 0;
}

static UINT __stdcall RunReaderThread(PVOID param)
{
    ULONGLONG localValue = 0;

    UNREFERENCED_PARAMETER(param);

    for (DWORD i = 0; i < gs_readGoalCount; ++i)
    {
        AcquireSRWLockShared(&gs_dataLock);
        localValue = gs_sharedData;
        ReleaseSRWLockShared(&gs_dataLock);
        gs_readSink = localValue;
    }

    return 0;
}

int main(void)
{
    SYSTEM_INFO systemInfo = { 0 };
    GetSystemInfo(&systemInfo);

    DWORD writerCount = 2;
    DWORD readerCount =
        (systemInfo.dwNumberOfProcessors > writerCount) ? (systemInfo.dwNumberOfProcessors - writerCount) : 1;
    DWORD totalThreads = writerCount + readerCount;
    if (totalThreads > MAXIMUM_WAIT_OBJECTS)
    {
        totalThreads = MAXIMUM_WAIT_OBJECTS;
    }

    HANDLE* threads = (HANDLE*)calloc(totalThreads, sizeof(*threads));
    if (threads == NULL)
    {
        ULONG dosError = 0;
        _get_doserrno(&dosError);
        HandleErrorAndFail(L"calloc failed for threads", (DWORD)dosError, TRUE);
    }

    InitializeSRWLock(&gs_dataLock);

    LOG_INFO(L"Initializing Threads... (Writers: %lu, Readers: %lu)", writerCount, readerCount);

    for (DWORD i = 0; i < writerCount; ++i)
    {
        threads[i] = (HANDLE)_beginthreadex(NULL, 0, RunWriterThread, NULL, 0, NULL);
        if (threads[i] == NULL)
        {
            ULONG dosError = 0;
            _get_doserrno(&dosError);
            HandleErrorAndFail(L"_beginthreadex (Writer) failed", (DWORD)dosError, TRUE);
        }
    }

    for (DWORD i = writerCount; i < totalThreads; ++i)
    {
        threads[i] = (HANDLE)_beginthreadex(NULL, 0, RunReaderThread, NULL, 0, NULL);
        if (threads[i] == NULL)
        {
            ULONG dosError = 0;
            _get_doserrno(&dosError);
            HandleErrorAndFail(L"_beginthreadex (Reader) failed", (DWORD)dosError, TRUE);
        }
    }

    LOG_INFO(L"Processing Tasks...");

    DWORD waitResult = WaitForMultipleObjects(totalThreads, threads, TRUE, INFINITE);
    if (waitResult == WAIT_FAILED)
    {
        HandleErrorAndFail(L"WaitForMultipleObjects failed", GetLastError(), FALSE);
    }

    for (DWORD i = 0; i < totalThreads; ++i)
    {
        if (CloseHandle(threads[i]) == FALSE)
        {
            HandleErrorAndFail(L"CloseHandle failed", GetLastError(), FALSE);
        }
        threads[i] = NULL;
    }

    const ULONGLONG expectedResult = (ULONGLONG)writerCount * (ULONGLONG)gs_writeGoalCount;
    wprintf(L"\n--- Result ---\n"
            L"Writer Threads  : %lu\n"
            L"Reader Threads  : %lu\n"
            L"Expected Result : %llu\n"
            L"Actual Result   : %llu\n",
            writerCount, readerCount, expectedResult, gs_sharedData);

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

    return 0;
}
