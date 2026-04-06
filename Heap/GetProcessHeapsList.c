#include "heap/GetProcessHeapsList.h"

#ifndef PHNT_VERSION
#define PHNT_VERSION PHNT_WIN11
#endif
#include <phnt.h>

//
// GetRtlpProcessHeaps
//
PRTLP_PROCESS_HEAPS_ENTRY GetRtlpProcessHeaps() {
    PRTLP_PROCESS_HEAPS_ENTRY pResult = NULL;

    PPEB pPeb = NtCurrentPeb();

    // get ntdll .data address and size ( used to validate RtlpProcessHeaps )
    PVOID pNtdllImage = 0;
    PBYTE pNtdllDataSection = NULL;
    DWORD dwNtdllDataSize = 0;
    { // can you tell i dont want to copy sanitized pe utilities from my other codebase? :3 
        pNtdllImage = ((PLDR_DATA_TABLE_ENTRY)pPeb->Ldr->InLoadOrderModuleList.Flink->Flink)->DllBase;
        PIMAGE_DOS_HEADER pDos = (PIMAGE_DOS_HEADER)pNtdllImage;
        PIMAGE_NT_HEADERS pNt = (PIMAGE_NT_HEADERS)((ULONG_PTR)pNtdllImage + pDos->e_lfanew);
        PIMAGE_SECTION_HEADER pFirstSection = (PIMAGE_SECTION_HEADER)((ULONG_PTR)&pNt->OptionalHeader + pNt->FileHeader.SizeOfOptionalHeader);
        for (ULONG i = 0; i < pNt->FileHeader.NumberOfSections; ++i) {
            if (0x000000617461642e == *(PULONG64)pFirstSection[i].Name) { // (pls dont use this, its an example)
                pNtdllDataSection = (ULONG_PTR)pNtdllImage + pFirstSection[i].VirtualAddress;
                dwNtdllDataSize   = pFirstSection[i].Misc.VirtualSize;
                break;
            }
        }
    }

    if (pNtdllDataSection == NULL || dwNtdllDataSize == 0) {
        return NULL;
    }

    // get the process heap base & initial commit size from peb
    ULONG_PTR uProcessHeap = (ULONG_PTR)pPeb->ProcessHeap;
    ULONG_PTR uProcessHeapCommit = (ULONG_PTR)pPeb->HeapSegmentCommit;

    ULONG_PTR uOffset;
    for (uOffset = _NT_HEAP_ESTIMATED_SIZE;
        uOffset + sizeof(RTLP_PROCESS_HEAPS_ENTRY) < uProcessHeapCommit;
        uOffset += sizeof(ULONG_PTR)
        ) {

        /* == Read Qword @ Current Position == */
        ULONG_PTR uCurrentPosition = uProcessHeap + uOffset;
        ULONG_PTR uCurrentQword = *(PULONG_PTR)uCurrentPosition;

        // ensure current position contains the process heap address
        if (uCurrentQword != uProcessHeap) {
            continue;
        }

        // get RTLP_PROCESS_HEAPS_ENTRY from offset relative to RTLP_PROCESS_HEAPS_ENTRY.Heap ( at offset 0x10 in RTLP_PROCESS_HEAPS_ENTRY )
        PRTLP_PROCESS_HEAPS_ENTRY pPotentialEntry = (PRTLP_PROCESS_HEAPS_ENTRY)(uCurrentPosition - 0x10);

        /* == Validate ProcessHeap Entry == */
        {

            if (pPotentialEntry->Flink == NULL) {
                continue;
            }

            if (pPotentialEntry->Blink == NULL) {
                continue;
            }

            if (pPotentialEntry->Heap == NULL) {
                continue;
            }

        }

        // the previous link of ProcessHeaps entry will be ntdll.RtlpProcessHeaps
        PRTLP_PROCESS_HEAPS_ENTRY pPotentialStart = pPotentialEntry->Blink;

        /* == Validate RtlpProcessHeaps Entry == */
        {

            // ensure pPotentialStart is in .data ( RtlpProcessHeaps is in ntdlls .data section )
            if ((PBYTE)pPotentialStart < pNtdllDataSection ||
                ((PBYTE)pPotentialStart + sizeof(LIST_ENTRY)) >= (pNtdllDataSection + dwNtdllDataSize)
                ) {
                continue;
            }

            // ensure previous link (RtlpProcessHeaps entry) has a previous link
            if (pPotentialStart->Blink == NULL) {
                continue;
            }

            // ensure previous link (RtlpProcessHeaps entry) points to next link (ProcessHeaps entry)
            if (pPotentialStart->Flink != pPotentialEntry) {
                continue;
            }

        }

        /* == Walk Links & Validate Data == */
        for (PRTLP_PROCESS_HEAPS_ENTRY pStartIterator = pPotentialEntry->Flink;
            pStartIterator != pPotentialStart;
            pStartIterator = pStartIterator->Flink
            ) {

            // all entries need next link, previous link, and heap
            if (pStartIterator->Flink == NULL || pStartIterator->Blink == NULL || pStartIterator->Heap == NULL) {
                pPotentialStart = 0;
                break;
            }

            // ensure previous links next link is correct
            if (pStartIterator->Blink->Flink != pStartIterator) {
                pPotentialStart = 0;
                break;
            }

        }

        // set result to validated entry
        pResult = pPotentialStart;
        break;
    }

    return pResult;
}

//
// BuildOldHeapArray
//
VOID BuildOldHeapArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PHEAP* pOutList, PULONG pInOutNumberOfHeaps) {
    ULONG uMaxHeaps = *pInOutNumberOfHeaps;

    *pInOutNumberOfHeaps = 0;

    for (PRTLP_PROCESS_HEAPS_ENTRY pEntry = pRtlpProcessHeaps->Flink;
        pEntry != pRtlpProcessHeaps && *pInOutNumberOfHeaps < uMaxHeaps;
        pEntry = pEntry->Flink
        ) {

        if (!pEntry) {
            return;
        }

        PHEAP pHeap = pEntry->Heap;

        pOutList[(*pInOutNumberOfHeaps)++] = pHeap;
    }
}

//
// BuildHeapEntryCopyArray
//
VOID BuildHeapEntryCopyArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PRTLP_PROCESS_HEAPS_ENTRY pOutList, PULONG pInOutNumberOfHeaps) {
    ULONG uMaxHeaps = *pInOutNumberOfHeaps;

    *pInOutNumberOfHeaps = 0;

    for (PRTLP_PROCESS_HEAPS_ENTRY pEntry = pRtlpProcessHeaps->Flink;
        pEntry != pRtlpProcessHeaps && *pInOutNumberOfHeaps < uMaxHeaps;
        pEntry = pEntry->Flink
        ) {

        if (!pEntry) {
            return;
        }

        memcpy(&pOutList[(*pInOutNumberOfHeaps)++], pEntry, sizeof(RTLP_PROCESS_HEAPS_ENTRY));
    }
}

//
// BuildHeapEntryAddrArray
//
VOID BuildHeapEntryAddrArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PRTLP_PROCESS_HEAPS_ENTRY* pOutList, PULONG pInOutNumberOfHeaps) {
    ULONG uMaxHeaps = *pInOutNumberOfHeaps;

    *pInOutNumberOfHeaps = 0;

    for (PRTLP_PROCESS_HEAPS_ENTRY pEntry = pRtlpProcessHeaps->Flink;
        pEntry != pRtlpProcessHeaps && *pInOutNumberOfHeaps < uMaxHeaps;
        pEntry = pEntry->Flink
        ) {

        if (!pEntry) {
            return;
        }

        pOutList[(*pInOutNumberOfHeaps)++] = pEntry;
    }
}