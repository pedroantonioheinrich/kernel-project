#ifndef SDK_WIN32_H
#define SDK_WIN32_H
#include <stdint.h>
typedef uint32_t DWORD,HANDLE;
typedef int32_t BOOL;
#define WINAPI __attribute__((stdcall))
extern volatile uint32_t win_iat[],win_user_iat[];
#define WIN_IAT(i) ((uintptr_t)win_iat[(i)])
#define WIN_USER_IAT ((uintptr_t)win_user_iat[0])
#define ExitProcess ((void (WINAPI *)(DWORD))WIN_IAT(0))
#define GetStdHandle ((HANDLE (WINAPI *)(DWORD))WIN_IAT(1))
#define WriteFile ((BOOL (WINAPI *)(HANDLE,const void*,DWORD,DWORD*,void*))WIN_IAT(2))
#define GetTickCount ((DWORD (WINAPI *)(void))WIN_IAT(3))
#define Sleep ((void (WINAPI *)(DWORD))WIN_IAT(4))
#define GetCurrentProcessId ((DWORD (WINAPI *)(void))WIN_IAT(5))
#define VirtualAlloc ((void* (WINAPI *)(void*,DWORD,DWORD,DWORD))WIN_IAT(6))
#define VirtualFree ((BOOL (WINAPI *)(void*,DWORD,DWORD))WIN_IAT(7))
#define CreateFileA ((HANDLE (WINAPI *)(const char*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE))WIN_IAT(8))
#define ReadFile ((BOOL (WINAPI *)(HANDLE,void*,DWORD,DWORD*,void*))WIN_IAT(9))
#define CloseHandle ((BOOL (WINAPI *)(HANDLE))WIN_IAT(10))
#define GetLastError ((DWORD (WINAPI *)(void))WIN_IAT(11))
#define GetModuleHandleA ((HANDLE (WINAPI *)(const char*))WIN_IAT(12))
#define GetProcAddress ((void* (WINAPI *)(HANDLE,const char*))WIN_IAT(13))
#define LoadLibraryA ((HANDLE (WINAPI *)(const char*))WIN_IAT(14))
#define FreeLibrary ((BOOL (WINAPI *)(HANDLE))WIN_IAT(15))
#define GetModuleFileNameA ((DWORD (WINAPI *)(HANDLE,char*,DWORD))WIN_IAT(16))
#define GetCommandLineA ((char* (WINAPI *)(void))WIN_IAT(17))
#define SetLastError ((void (WINAPI *)(DWORD))WIN_IAT(18))
#define GetFileSize ((DWORD (WINAPI *)(HANDLE,DWORD*))WIN_IAT(19))
#define SetFilePointer ((DWORD (WINAPI *)(HANDLE,int32_t,int32_t*,DWORD))WIN_IAT(20))
#define GetProcessHeap ((HANDLE (WINAPI *)(void))WIN_IAT(21))
#define HeapAlloc ((void* (WINAPI *)(HANDLE,DWORD,DWORD))WIN_IAT(22))
#define HeapFree ((BOOL (WINAPI *)(HANDLE,DWORD,void*))WIN_IAT(23))
#define HEAP_ZERO_MEMORY 8u
#define FILE_BEGIN 0u
#define FILE_CURRENT 1u
#define FILE_END 2u
#define MessageBoxA ((int (WINAPI *)(HANDLE,const char*,const char*,DWORD))WIN_USER_IAT)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define CREATE_ALWAYS 2u
#define OPEN_EXISTING 3u
#define FILE_ATTRIBUTE_NORMAL 128u
#define INVALID_HANDLE_VALUE 0xffffffffu
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define MEM_RELEASE 0x8000u
#define PAGE_READWRITE 4u
#define MB_OK 0u
#endif
