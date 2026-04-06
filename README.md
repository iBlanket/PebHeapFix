# PebHeapFix
PEB ProcessHeaps is no longer filled in Windows 11. This POC shows how to enumerate the new heap entries without RtlEnumProcessHeaps.

## Reversal

### Current
```c
//
// RtlpProcessHeapsInsert
//  Post-removal of PEBs ProcessHeaps & NumberOfHeaps fields.
//  Use of ProcessHeaps & NumberOfHeaps will only reveal the current ProcessHeap
// 
//  Heap list information is now in RtlpProcessHeaps ( RTLP_PROCESS_HEAPS_ENTRY )
// 
//  Seen in Windows 11 24H2
//  Consumer, Pro, & Iot Enterprise Ltsc ( March 2025 - April 2026 )
// 
// Called in RtlpCreateHeap
//
LONG __fastcall RtlpProcessHeapsInsert(PVOID Heap, BYTE Flags) {
    LONG Result; // esi
    PBYTE ProcessHeap; // r14
    PBYTE HeapData; // rax
    PLIST_ENTRY HeapEntryLinks; // rbx
    PLIST_ENTRY Blink; // rax
    PPEB Peb; // rdx

    Result = 0;

    ProcessHeap = (PBYTE)NtCurrentPeb()->ProcessHeap;

    // is creating process heap
    if (!ProcessHeap)
        ProcessHeap = (PBYTE)Heap;

    // allocate heap data
    HeapData = (PBYTE)RtlAllocateHeap(ProcessHeap, 8LL, 48LL);
    HeapEntryLinks = (PLIST_ENTRY)HeapData;

    if (HeapData) {
        // fill heap data
        *((_QWORD*)HeapData + 2) = Heap;
        *((_DWORD*)HeapData + 6) = Flags & 3;
        *((_QWORD*)HeapData + 5) = 0LL;

        RtlEnterCriticalSection(&RtlpProcessHeapsLock);

        // set internal heap data to list entry
        if (*((_DWORD*)Heap + 4) == 0xDDEEDDEE)
            *((_QWORD*)Heap + 7) = HeapEntryLinks;
        else
            *((_QWORD*)Heap + 49) = HeapEntryLinks;

        // validate RtlpProcessHeaps
        Blink = RtlpProcessHeaps.Blink;
        if (RtlpProcessHeaps.Blink->Flink != &RtlpProcessHeaps)
            __fastfail(3u);

        // set list entry data
        HeapEntryLinks->Flink = &RtlpProcessHeaps;
        HeapEntryLinks->Blink = Blink;

        // insert entry
        Blink->Flink = HeapEntryLinks;
        RtlpProcessHeaps.Blink = HeapEntryLinks;

        // ONLY if this the newly created ProcessHeap
        if (ProcessHeap == Heap) {
            Peb = NtCurrentPeb();

            // set NumberOfHeaps to 1 ( for single entry )
            Peb->NumberOfHeaps = 1;

            // set ProcessHeaps index 0 to ProcessHeap
            Peb->ProcessHeaps[0] = Heap;
        }

        RtlLeaveCriticalSection(&RtlpProcessHeapsLock);

    } else {

        return 0xC000009A;
    }

    return Result;
}
```

### Previous
```c
//
// RtlpAddHeapToUnprotectedList
//  Pre-removal Updating of PEB ProcessHeaps & NumberOfHeaps 
// 
//  Seen in Windows 11 23H2
//  Consumer ( November 2024 )
// 
// Called in RtlpMoveHeapBetweenLists & RtlProtectHeap
//
VOID __fastcall RtlpAddHeapToUnprotectedList(PVOID Heap) {
    PPEB Peb; // rbx
    DWORD TotalHeaps; // edi
    DWORD MaximumNumberOfHeaps; // eax
    WORD NumberOfHeaps; // ax
    DWORD NewHeapsReserve; // eax
    PVOID* _HeapsList; // rax
    PVOID* HeapsList; // rbp
    PVOID* ProcessHeaps; // r8

    Peb = NtCurrentPeb();

    TotalHeaps = Peb->NumberOfHeaps + RtlpNumberOfProtectedHeaps;
    if (TotalHeaps < 0xFFFE)
    {
        // do we need reallocation
        MaximumNumberOfHeaps = Peb->MaximumNumberOfHeaps;
        if (TotalHeaps == MaximumNumberOfHeaps)
        {
            // get new number of heaps to allocate
            NewHeapsReserve = 2 * MaximumNumberOfHeaps;
            Peb->MaximumNumberOfHeaps = NewHeapsReserve;

            // allocate new heap list
            _HeapsList = (PVOID*)RtlAllocateHeap(NtCurrentPeb()->ProcessHeap, 0, 8LL * NewHeapsReserve);
            HeapsList = _HeapsList;

            if (!_HeapsList)
            {
                Peb->MaximumNumberOfHeaps = TotalHeaps;
                return;
            }

            // copy old list
            memmove(_HeapsList, Peb->ProcessHeaps, 8LL * Peb->NumberOfHeaps);

            // was old list in static memory or do we need to free it from heap
            ProcessHeaps = Peb->ProcessHeaps;
            if (ProcessHeaps != RtlpProcessHeapsListBuffer)
                RtlFreeHeap(NtCurrentPeb()->ProcessHeap, 0LL, ProcessHeaps);

            // set peb heap list
            Peb->ProcessHeaps = HeapsList;
        }

        // add heap to processheaps & increment count
        Peb->ProcessHeaps[Peb->NumberOfHeaps++] = Heap;
        NumberOfHeaps = Peb->NumberOfHeaps;

        // set heap data
        if (*((_DWORD*)Heap + 4) == 0xDDEEDDEE)
            *((_WORD*)Heap + 14) = NumberOfHeaps;
        else
            *((_WORD*)Heap + 104) = NumberOfHeaps;
    }
}

//
// RtlpMoveHeapBetweenLists
//  Pre-removal Updating of PEB ProcessHeaps & NumberOfHeaps 
// 
//  Seen in Windows 11 23H2
//  Consumer ( November 2024 )
//  
// Called in RtlCreateHeap & RtlDestroyHeap
//
// Not Included Here But Also Removed in 24H2:
//  RtlpAddHeapToProtectedList
//  RtlpRemoveHeapFromUnprotectedList
//  RtlpRemoveHeapFromProtectedList
//
VOID __fastcall RtlpMoveHeapBetweenLists(PVOID Heap, DWORD RemoveUnprotectedProtected, DWORD AddUnprotectedProtected, DWORD Flags) {
    if (!Flags)
        RtlEnterCriticalSection(&RtlpProcessHeapsListLock);

    if (RemoveUnprotectedProtected == 2)
        RtlpRemoveHeapFromProtectedList(Heap);
    else if (RemoveUnprotectedProtected == 1)
        RtlpRemoveHeapFromUnprotectedList(Heap);

    if (AddUnprotectedProtected == 2)
        RtlpAddHeapToProtectedList(Heap);
    else if (AddUnprotectedProtected == 1)
        RtlpAddHeapToUnprotectedList(Heap);

    if (!Flags && !--dword_18018506C)
        RtlExitCriticalSection(&RtlpProcessHeapsListLock)
}
```

## Details
Windows 11 recently(?) removed the normal behavior for the PEBs ProcessHeaps & NumberOfHeaps. 
ProcessHeaps previously contained the address of an array of heap pointers & NumberOfHeaps contained the number of heaps. 
Now only ProcessHeaps[0] is set (to ProcessHeap) & NumberOfHeaps is always 1 (for the only heap pointer, ProcessHeap @ index 0)

I was quite surprised when I realized this because I have used (and have seen people use) ProcessHeaps & NumberOfHeaps for enumerating heaps fairly often.
The way they removed this makes most programs that access ProcessHeaps & NumberOfHeaps still function, but they have reduced visibility as the data is
no longer complete.

I wanted a way to enumerate heaps that didnt require calling RtlEnumerateHeaps or using static offsets.

This was a bit tricky but I thankfully found a pretty easy way to get RtlpProcessHeaps from PEB.ProcessHeap:
Since RtlpProcessHeapsInsert uses the ProcessHeap to allocate entries & is called when the ProcessHeap is created
the heap entry for ProcessHeap should always (probably) be within the initial commit of the heap.
we can simply look for ProcessHeap in the heaps initial commit region, check if it matches what we expect from heap entry data
and get RTLP_PROCESS_HEAPS_ENTRY because we know entry.Heap is at offset 0x10 in RTLP_PROCESS_HEAPS_ENTRY. 

It might be naive to assume this will work for future Windows versions as it relies on RtlpProcessHeapsInsert being consistently implemented & maintaining
its current functionality. I don't think the core of heap entry data will change ( Flink, Blink, Heap ) and I don't think theres any reason for them to change
where/when the ProcessHeap entry is allocated so I feel somewhat confident this will continue to work.

From my tests this does <200 8 byte reads from the ProcessHeap which is quite a lot compared to just reading the ProcessHeaps list but isnt insane. 
The search region can be reduced by increasing _NT_HEAP_ESTIMATED_SIZE although im not sure how much it can be reliably increased. Its probably better to be broad
because you only need to find RtlpProcessHeaps once.
