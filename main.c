#include "Heap/GetProcessHeapsList.h"

#ifndef PHNT_VERSION
#define PHNT_VERSION PHNT_WIN11
#endif
#include <phnt.h>

#include <stdio.h>

//
// EnumerateHeapEntries
// 
//  Partial impl of EnumProcessHeaps
//
VOID EnumerateHeapEntries(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps) {
    PHEAP pProcessHeap = NtCurrentPeb()->ProcessHeap;

    for (PRTLP_PROCESS_HEAPS_ENTRY pEntry = pRtlpProcessHeaps->Flink;
        pEntry != pRtlpProcessHeaps;
        pEntry = pEntry->Flink
        ) {

        if (!pEntry) {
            return;
        }

        PHEAP pHeap = pEntry->Heap;

        BOOLEAN bIsLocked = (pEntry->Flags & 1);
        BOOLEAN bIsProtected = (pEntry->Flags & 2);
        BOOLEAN bIsSegmentHeap = (pEntry->Flags & 4);

        BOOLEAN bIsProcessHeap = (pHeap == pProcessHeap);

        // ...
    }
}

//
// RestorePebProcessHeaps
// 
//  This is just silly.
//
VOID RestorePebProcessHeaps(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps) {
    PPEB pPeb = NtCurrentPeb();

    // copy all heap pointers to the ProcessHeaps table & set NumberOfHeaps
    ULONG uNumberOfHeaps = pPeb->MaximumNumberOfHeaps;
    BuildOldHeapArray(pRtlpProcessHeaps, &pPeb->ProcessHeaps[0], &uNumberOfHeaps);
    pPeb->NumberOfHeaps = uNumberOfHeaps;

    // enumerate heap pointers like previous windows versions
    for (ULONG i = 0; i < pPeb->NumberOfHeaps; ++i) {
        PHEAP pHeap = pPeb->ProcessHeaps[i];

    }
}

//
// main
//
int main() {
    PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps = GetRtlpProcessHeaps();
    if (!pRtlpProcessHeaps) {
        DebugBreak();
        return 0;
    }

    // create a few heaps and allocate some nonsense
    for (ULONG i = 0; i < 5; ++i) {
        PVOID pHeap = RtlCreateHeap(HEAP_GROWABLE, 0, 0, 0, 0, 0);
        if (!pHeap) {
            DebugBreak();
            break;
        }

        for (ULONG j = 0; j < 5; ++j) {
            PVOID pAllocation = RtlAllocateHeap(pHeap, 0, 256);
            if (pAllocation) {
                memset(pAllocation, i * j, 256);
            }
        }
    }

    // show data is removed from peb :(
    printf("PEB.ProcessHeap:   0x%p\n", NtCurrentPeb()->ProcessHeap);
    printf("PEB.ProcessHeaps:  0x%p\n", NtCurrentPeb()->ProcessHeaps);
    printf("PEB.NumberOfHeaps: %u\n\n", NtCurrentPeb()->NumberOfHeaps);

    // only ProcessHeap will be printed on 24H2
    printf("Printing PEB.ProcessHeaps\n");
    for (ULONG i = 0; i < NtCurrentPeb()->NumberOfHeaps; ++i) {
        printf(" 0x%p\n", NtCurrentPeb()->ProcessHeaps[i]);
    }


    // fill pebs ProcessHeaps & set NumberOfHeaps
    printf("\nRestoring PEB.ProcessHeap & PEB.NumberOfHeaps...\n\n");
    RestorePebProcessHeaps(pRtlpProcessHeaps);


    // hooray! (hopefully)
    printf("Printing PEB.ProcessHeaps\n");
    for (ULONG i = 0; i < NtCurrentPeb()->NumberOfHeaps; ++i) {
        printf(" 0x%p\n", NtCurrentPeb()->ProcessHeaps[i]);
    }

    return 0;
}