#pragma once
#include <phnt_windows.h>

//
// _NT_HEAP_ESTIMATED_SIZE
//
#define _NT_HEAP_ESTIMATED_SIZE 0x2C0


#ifdef __cplusplus
extern "C" {
#endif

    //
    // _HEAP
    //
    typedef struct _HEAP HEAP, * PHEAP;

#pragma pack(push, 1) // not needed

    //
    // _RTLP_PROCESS_HEAPS_ENTRY
    // 
    // Following the head node in .data is RtlpProcessHeapsLock @ RtlpProcessHeaps+0x20
    // it can be used to access this safely.
    //
    typedef struct _RTLP_PROCESS_HEAPS_ENTRY {
        union {
            struct {
                struct _RTLP_PROCESS_HEAPS_ENTRY* Flink;  // 0 - 8
                struct _RTLP_PROCESS_HEAPS_ENTRY* Blink;  // 8 - 16
            };
            LIST_ENTRY ListEntry;                         // 0 - 16
        };

        PHEAP   Heap;      // 16 - 24
        DWORD   Flags;     // 24 - 28
        BYTE    _Pad0[12]; // 28 - 40
        ULONG64 _Unknown;  // 40 - 48
    } RTLP_PROCESS_HEAPS_ENTRY, * PRTLP_PROCESS_HEAPS_ENTRY;

#pragma pack(pop) // not needed

#ifdef __cplusplus
}
#endif