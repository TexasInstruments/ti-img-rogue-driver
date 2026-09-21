/*************************************************************************/ /*!
@File
@Title          Functions for creating and reading proc filesystem entries.
@Copyright      Copyright (c) Imagination Technologies Ltd. All Rights Reserved
@License        Dual MIT/GPLv2

The contents of this file are subject to the MIT license as set out below.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

Alternatively, the contents of this file may be used under the terms of
the GNU General Public License Version 2 ("GPL") in which case the provisions
of GPL are applicable instead of those above.

If you wish to allow use of your version of this file only under the terms of
GPL, and not to allow others to use your version of this file under the terms
of the MIT license, indicate your decision by deleting the provisions above
and replace them with the notice and other provisions required by GPL as set
out in the file called "GPL-COPYING" included in this distribution. If you do
not delete the provisions above, a recipient may use your version of this file
under the terms of either the MIT license or GPL.

This License is also included in this distribution in the file called
"MIT-COPYING".

EXCEPT AS OTHERWISE STATED IN A NEGOTIATED AGREEMENT: (A) THE SOFTWARE IS
PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
PURPOSE AND NONINFRINGEMENT; AND (B) IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/ /**************************************************************************/

#ifndef PROCESS_STATS_H
#define PROCESS_STATS_H

#include <powervr/mem_types.h>

#include "pvrsrv_error.h"
#include "allocmem.h"
#include "cache_ops.h"
#include "device.h"
#include "connection_server.h"

/*
 * The publishing of Process Stats is controlled by the
 * PVRSRV_ENABLE_PROCESS_STATS build option. The recording of all Memory
 * allocations is controlled by the PVRSRV_ENABLE_MEMORY_STATS build option.
 *
 * Note: There will be a performance degradation with memory allocation
 *       recording enabled!
 */

/*
 * Kernel-mode physheap per-pid stats tracking requires both PROCESS_STATS and
 * PERPID_STATS to be enabled in addition to PHYSHEAP_PERPID_STATS.
 */
#if defined(PVRSRV_ENABLE_PHYSHEAP_PERPID_STATS) && \
    defined(PVRSRV_ENABLE_PROCESS_STATS) && \
    defined(PVRSRV_ENABLE_PERPID_STATS)
#define PVRSRV_ENABLE_PHYSHEAP_PERPID_KM_STATS
#endif


/*
 * Memory types which can be tracked...
 */
typedef enum {
	PVRSRV_MEM_ALLOC_TYPE_KMALLOC_BYTES,			/* memory allocated by kmalloc() */
	PVRSRV_MEM_ALLOC_TYPE_VMALLOC_BYTES,			/* memory allocated by vmalloc() */
	PVRSRV_MEM_ALLOC_TYPE_ALLOC_PT_UMA_PAGED_BYTES,	/* pages allocated from UMA to hold page table information */
	PVRSRV_MEM_ALLOC_TYPE_VMAP_PT_UMA_BYTES,		/* ALLOC_PT_UMA_PAGED_BYTES mapped to kernel address space */
	PVRSRV_MEM_ALLOC_TYPE_ALLOC_PT_LMA_PAGED_BYTES,	/* pages allocated from LMA to hold page table information */
	PVRSRV_MEM_ALLOC_TYPE_IOREMAP_PT_LMA_BYTES,		/* ALLOC_PT_LMA_PAGED_BYTES mapped to kernel address space */
	PVRSRV_MEM_ALLOC_TYPE_ALLOC_LMA_PAGED_BYTES,	/* pages allocated from LMA */
	PVRSRV_MEM_ALLOC_TYPE_ALLOC_UMA_PAGES,			/* pages allocated from UMA */
	PVRSRV_MEM_ALLOC_TYPE_ZOMBIE_LMA_PAGED_BYTES,	/* zombie pages allocated from LMA */
	PVRSRV_MEM_ALLOC_TYPE_ZOMBIE_UMA_PAGED_BYTES,	/* zombie pages allocated from UMA */
	PVRSRV_MEM_ALLOC_TYPE_MAP_UMA_LMA_PAGED_BYTES,	/* mapped UMA/LMA pages */
	PVRSRV_MEM_ALLOC_TYPE_UMA_POOL_PAGES,			/* pages in the page pool */
	PVRSRV_MEM_ALLOC_TYPE_DMA_BUF_IMPORT_BYTES,		/* dma-buf imports */
	PVRSRV_MEM_ALLOC_TYPE_DMA_BUF_ZOMBIE_BYTES,		/* dma-buf zombie */

	/* Must be the last enum... */
	PVRSRV_MEM_ALLOC_TYPE_COUNT
} PVRSRV_MEM_ALLOC_TYPE;

/*
 * Functions for managing the processes recorded...
 */
PVRSRV_ERROR PVRSRVStatsInitialise(void);
void PVRSRVStatsDestroy(void);
void PVRSRVStatsDestroyDI(void);

PVRSRV_ERROR PVRSRVStatsRegisterProcess(IMG_HANDLE* phProcessStats);

void PVRSRVStatsDeregisterProcess(IMG_HANDLE hProcessStats);

PVRSRV_ERROR PVRSRVStatsDeviceConnect(PVRSRV_DEVICE_NODE *psDeviceNode);

void PVRSRVStatsDeviceDisconnect(PVRSRV_DEVICE_NODE *psDeviceNode);

/*
 * Functions for recording the statistics...
 */

void PVRSRVStatsIncrMemAllocStat(PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                 size_t uiBytes,
                                 IMG_PID uiPid);

/*
 * Increases the memory stat for eAllocType. Tracks the allocation size value
 * by inserting a value into a hash table with uiCpuVAddr as key.
 * Pair with PVRSRVStatsDecrMemAllocStatAndUntrack().
 */
void PVRSRVStatsIncrMemAllocStatAndTrack(PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                         size_t uiBytes,
                                         IMG_UINT64 uiCpuVAddr,
                                         IMG_PID uiPid);

void PVRSRVStatsDecrMemAllocStat(PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                 size_t uiBytes,
                                 IMG_PID uiPid);

/*
 * Decrease the memory stat for eAllocType. Takes the allocation size value
 * from the hash table with uiCpuVAddr as key.
 * Pair with PVRSRVStatsIncrMemAllocStatAndTrack().
 */
void PVRSRVStatsDecrMemAllocStatAndUntrack(PVRSRV_MEM_ALLOC_TYPE eAllocType,
									IMG_UINT64 uiCpuVAddr);

void PVRSRVStatsDeviceMemAllocStatIncr(PVRSRV_DEVICE_NODE *psDeviceNode,
                                       PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                       PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                       size_t uiBytes,
                                       IMG_PID uiPid);

void PVRSRVStatsDeviceMemAllocStatDecr(PVRSRV_DEVICE_NODE *psDeviceNode,
                                       PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                       PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                       size_t uiBytes,
                                       IMG_PID uiPid);

void PVRSRVStatsDeviceMemAllocStatZombify(PVRSRV_DEVICE_NODE *psDeviceNode,
                                          PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                          PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                          PVRSRV_MEM_ALLOC_TYPE eZombieType,
                                          size_t uiBytes,
                                          IMG_PID uiPid);

void _PVRSRVStatsAddMemAllocRecord(PVRSRV_DEVICE_NODE *psDeviceNode,
                                   PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                   PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                   void *pvCpuVAddr,
                                   IMG_CPU_PHYADDR sCpuPAddr,
                                   size_t uiBytes,
                                   IMG_PID currentPid
                                   DEBUG_MEMSTATS_PARAMS);

void _PVRSRVStatsRemoveMemAllocRecord(PVRSRV_DEVICE_NODE *psDeviceNode,
                                      PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                      PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                      IMG_UINT64 ui64Key,
                                      IMG_PID currentPid);

void _PVRSRVStatsTransferMemAllocRecord(PVRSRV_DEVICE_NODE *psDeviceNode,
                                        PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                        PVRSRV_MEM_ALLOC_TYPE eCurrentType,
                                        PVRSRV_MEM_ALLOC_TYPE eTargetType,
                                        IMG_UINT64 ui64Key,
                                        IMG_PID currentPid
                                        DEBUG_MEMSTATS_PARAMS);

static inline void
PVRSRVStatsAddMemAllocRecord(PVRSRV_MEM_ALLOC_TYPE eAllocType,
                             void *pvCpuVAddr,
                             IMG_CPU_PHYADDR sCpuPAddr,
                             size_t uiBytes,
                             IMG_PID uiPid
                             DEBUG_MEMSTATS_PARAMS)
{
	_PVRSRVStatsAddMemAllocRecord(NULL,
	                              0,
	                              eAllocType,
	                              pvCpuVAddr,
	                              sCpuPAddr,
	                              uiBytes,
	                              uiPid
	                              DEBUG_MEMSTATS_ARGS);
}

static inline void
PVRSRVStatsAddDeviceMemAllocRecord(PVRSRV_DEVICE_NODE *psDeviceNode,
                                   PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                   PVRSRV_MEM_ALLOC_TYPE eAllocType,
                                   void *pvCpuVAddr,
                                   IMG_CPU_PHYADDR sCpuPAddr,
                                   size_t uiBytes,
                                   IMG_PID uiPid
                                   DEBUG_MEMSTATS_PARAMS)
{
	_PVRSRVStatsAddMemAllocRecord(psDeviceNode,
	                              ui32PhysHeapUsage,
	                              eAllocType,
	                              pvCpuVAddr,
	                              sCpuPAddr,
	                              uiBytes,
	                              uiPid
	                              DEBUG_MEMSTATS_ARGS);
}

#define PVRSRVStatsRemoveMemAllocRecord(_type, _key, _pid) \
	_PVRSRVStatsRemoveMemAllocRecord(NULL, 0, _type, _key, _pid)

#define PVRSRVStatsRemoveDeviceMemAllocRecord(_devnode, _usage, _type, _key, _pid) \
	_PVRSRVStatsRemoveMemAllocRecord(_devnode, _usage, _type, _key, _pid)

static inline void
PVRSRVStatsTransferMemAllocRecord(PVRSRV_MEM_ALLOC_TYPE eCurrentType,
                                  PVRSRV_MEM_ALLOC_TYPE eTargetType,
                                  IMG_UINT64 ui64Key,
                                  IMG_PID uiPid
                                  DEBUG_MEMSTATS_PARAMS)
{
	_PVRSRVStatsTransferMemAllocRecord(NULL,
	                                   0,
	                                   eCurrentType,
	                                   eTargetType,
	                                   ui64Key,
	                                   uiPid
	                                   DEBUG_MEMSTATS_ARGS);
}

static inline void
PVRSRVStatsTransferDeviceMemAllocRecord(PVRSRV_DEVICE_NODE *psDeviceNode,
                                        PHYS_HEAP_USAGE_FLAGS ui32PhysHeapUsage,
                                        PVRSRV_MEM_ALLOC_TYPE eCurrentType,
                                        PVRSRV_MEM_ALLOC_TYPE eTargetType,
                                        IMG_UINT64 ui64Key,
                                        IMG_PID uiPid
                                        DEBUG_MEMSTATS_PARAMS)
{
	_PVRSRVStatsTransferMemAllocRecord(psDeviceNode,
	                                   ui32PhysHeapUsage,
	                                   eCurrentType,
	                                   eTargetType,
	                                   ui64Key,
	                                   uiPid
	                                   DEBUG_MEMSTATS_ARGS);
}

void
PVRSRVStatsIncrMemAllocPoolStat(size_t uiBytes);

void
PVRSRVStatsDecrMemAllocPoolStat(size_t uiBytes);

PVRSRV_ERROR
PVRSRVStatsUpdateOOMStat(CONNECTION_DATA *psConnection,
						  PVRSRV_DEVICE_NODE *psDeviceNode,
						  IMG_UINT32 ui32OOMStatType,
						  IMG_PID pidOwner);

void PVRSRVStatsUpdateRenderContextStats(PVRSRV_DEVICE_NODE *psDeviceNode,
										 IMG_UINT32 ui32TotalNumPartialRenders,
										 IMG_UINT32 ui32TotalNumOutOfMemory,
										 IMG_UINT32 ui32TotalTAStores,
										 IMG_UINT32 ui32Total3DStores,
										 IMG_UINT32 ui32TotalCDMStores,
										 IMG_UINT32 ui32TotalTDMStores,
										 IMG_UINT32 ui32NumRayStores,
										 IMG_PID owner);

void PVRSRVStatsUpdateZSBufferStats(PVRSRV_DEVICE_NODE *psDeviceNode,
									IMG_UINT32 ui32NumReqByApp,
									IMG_UINT32 ui32NumReqByFW,
									IMG_PID owner);

void PVRSRVStatsUpdateFreelistStats(PVRSRV_DEVICE_NODE *psDeviceNode,
									IMG_UINT32 ui32NumGrowReqByApp,
									IMG_UINT32 ui32NumGrowReqByFW,
									IMG_UINT32 ui32InitFLPages,
									IMG_UINT32 ui32NumHighPages,
									IMG_PID    ownerPid);
#if defined(PVRSRV_ENABLE_CACHEOP_STATS)
void PVRSRVStatsUpdateCacheOpStats(PVRSRV_CACHE_OP uiCacheOp,
#if defined(PVRSRV_ENABLE_GPU_MEMORY_INFO) && defined(DEBUG)
								   IMG_DEV_VIRTADDR sDevVAddr,
								   IMG_DEV_PHYADDR sDevPAddr,
#endif
								   IMG_DEVMEM_SIZE_T uiOffset,
								   IMG_DEVMEM_SIZE_T uiSize,
								   IMG_UINT64 ui64ExecuteTimeMs,
								   IMG_BOOL bUserModeFlush,
								   IMG_PID ownerPid);
#endif

/* Functions used for calculating the memory usage statistics of a process */
PVRSRV_ERROR PVRSRVFindProcessMemStats(IMG_PID pid,
                                       IMG_UINT32 ui32ArrSize,
                                       IMG_BOOL bAllProcessStats,
                                       IMG_UINT64 *pui64MemoryStats);

typedef struct {
	IMG_UINT32 ui32Pid;
	IMG_UINT64 ui64KernelMemUsage;
	IMG_UINT64 ui64GraphicsMemUsage;
} PVRSRV_PER_PROCESS_MEM_USAGE;

PVRSRV_ERROR PVRSRVGetProcessMemUsage(IMG_UINT64 *pui64TotalMem,
                                      IMG_UINT32 *pui32NumberOfLivePids,
                                      PVRSRV_PER_PROCESS_MEM_USAGE **ppsPerProcessMemUsageData);

#if defined(PVRSRV_ENABLE_PHYSHEAP_PERPID_KM_STATS)
typedef struct {
	IMG_UINT64 aui64LiveStats[3]; /* CPU_LOCAL, GPU_LOCAL, GPU_PRIVATE. */
} PVRSRV_PHYSHEAP_PER_PROCESS_MEM_USAGE;

/*************************************************************************/ /*!
@Function       PVRSRVProcessPhysHeapUsageGet
@Description    Returns the number of bytes the process has allocated in each
                of the application physheaps. aui64LiveStats of the
                PVRSRV_PHYSHEAP_PER_PROCESS_MEM_USAGE struct will be set with the
                values of each physheap in the order, CPU_LOCAL, GPU_LOCAL,
                GPU_PRIVATE.
@Input          psDeviceNode    The device to query the usage from.
@Output         psUsage         The returned physheap values
@Return         PVRSRV_OK if successful, else a PVRSRV_ERROR value
*/ /**************************************************************************/
PVRSRV_ERROR PVRSRVProcessPhysHeapUsageGet(PVRSRV_DEVICE_NODE *psDeviceNode,
                                           PVRSRV_PHYSHEAP_PER_PROCESS_MEM_USAGE *psUsage);

/*************************************************************************/ /*!
@Function       PVRSRVPhysHeapPerProcessMemUsageStatGet
@Description    Returns the number of bytes the process has allocated a particular
                physheap. Only CPU_LOCAL, GPU_LOCAL, and GPU_PRIVATE are valid
                physheaps.
@Input          psUsage     The physheap values returned from
                            PVRSRVProcessPhysHeapUsageGet
@Input          ePhysHeap   The physheap to query against.
@Return         The number of bytes allocated in the specified physical heap.
*/ /**************************************************************************/
static inline
IMG_UINT64 PVRSRVPhysHeapPerProcessMemUsageStatGet(PVRSRV_PHYSHEAP_PER_PROCESS_MEM_USAGE *psUsage,
                                                   PVRSRV_PHYS_HEAP ePhysHeap)
{
	PVR_ASSERT(psUsage != NULL);
	PVR_ASSERT(ePhysHeap > PVRSRV_PHYS_HEAP_DEFAULT);
	PVR_ASSERT(ePhysHeap <= PVRSRV_PHYS_HEAP_APPCTX_LAST);

	return psUsage->aui64LiveStats[ePhysHeap - 1];
}
#endif

#endif /* PROCESS_STATS_H */
