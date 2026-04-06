#pragma once
#include "heap/RtlpProcessHeapsEntry.h"

#ifdef __cplusplus
extern "C" {
#endif

	//
	// GetRtlpProcessHeaps
	//  POC that uses method described in readme to get RtlpProcessHeaps from ProcessHeap
	//
	PRTLP_PROCESS_HEAPS_ENTRY GetRtlpProcessHeaps();

	/*
	*  Small poorly implemented utilities for examples
	*/
#pragma region

	//
	// BuildOldHeapArray
	//
	VOID BuildOldHeapArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PHEAP* pOutList, PULONG pInOutNumberOfHeaps);

	//
	// BuildHeapEntryCopyArray
	//
	VOID BuildHeapEntryCopyArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PRTLP_PROCESS_HEAPS_ENTRY pOutList, PULONG pInOutNumberOfHeaps);

	//
	// BuildHeapEntryAddrArray
	//
	VOID BuildHeapEntryAddrArray(PRTLP_PROCESS_HEAPS_ENTRY pRtlpProcessHeaps, PRTLP_PROCESS_HEAPS_ENTRY* pOutList, PULONG pInOutNumberOfHeaps);

#pragma endregion

#ifdef __cplusplus
}
#endif