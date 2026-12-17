#include "dk_memblock.h"
#include "dk_device.h"

using namespace dk::detail;

DkResult MemBlock::initialize(uint32_t flags, void* storage, uint32_t size)
{
	// Extract CPU/GPU access bits
	uint32_t cpuAccess = (flags >> DkMemBlockFlags_CpuAccessShift) & DkMemAccess_Mask;
	uint32_t gpuAccess = (flags >> DkMemBlockFlags_GpuAccessShift) & DkMemAccess_Mask;
	flags &= ~(DkMemBlockFlags_CpuAccessMask | DkMemBlockFlags_GpuAccessMask);

	// Extract special flags
	bool zeroFillInit = (flags & DkMemBlockFlags_ZeroFillInit) != 0;
	flags &= ~DkMemBlockFlags_ZeroFillInit;

	// Validate access bits for code memory
	if (flags & DkMemBlockFlags_Code)
	{
		// Ensure code memory can be accessed by the CPU
		if (cpuAccess == DkMemAccess_None)
			cpuAccess = DkMemAccess_Uncached;

		// It is invalid to request code memory that is not GPU accessible for obvious reasons...
		if (gpuAccess == DkMemAccess_None)
			return DkResult_BadInput;
	}

	// Validate access bits for image memory
	if (flags & DkMemBlockFlags_Image)
	{
		if (gpuAccess == DkMemAccess_None)
			return DkResult_BadInput;
	}

	// Insert back access bits into flags
	flags |= cpuAccess << DkMemBlockFlags_CpuAccessShift;
	flags |= gpuAccess << DkMemBlockFlags_GpuAccessShift;
	m_flags = flags;

	// All memory blocks live in the driver's heap, which is uncached and already
	// mapped on the GPU as pitch linear. Storage, if supplied, must come from it.
	if (!storage)
	{
		m_ownedMem = gm20b_mem_alloc(size);
		if (!m_ownedMem)
			return DkResult_OutOfMemory;
		storage = m_ownedMem;
	}
	else if (!gm20b_mem_valid(storage, size))
		return DkResult_BadInput;

	m_cpuAddr = storage;
	m_size = size;

	if (zeroFillInit)
	{
		for (uint32_t i = 0; i < size/4; i ++)
			static_cast<vu32*>(storage)[i] = 0;
	}

	getDevice()->incrNvMapCount();

	if (!isGpuNoAccess())
	{
		m_gpuAddrPitch = gm20b_mem_va(storage);
		if (isCode())
			m_codeSegOffset = getDevice()->getCodeSeg().calcOffset(m_gpuAddrPitch);

		if (flags & DkMemBlockFlags_Image)
		{
			// One mapping for block linear color, and one for images with a kind
			// of their own, which gets its kinds as images are created.
			m_gpuAddrGeneric = gm20b_va_alloc(size, 0x20000);
			m_gpuAddrCompressed = gm20b_va_alloc(size, 0x20000);
			if (!m_gpuAddrGeneric || !m_gpuAddrCompressed)
				return DkResult_OutOfMemory;
			if (gm20b_va_map(m_gpuAddrGeneric, storage, size, NvKind_Generic_16BX2) != GM20B_OK)
				return DkResult_Fail;
		}
	}

	return DkResult_Success;
}

void MemBlock::destroy()
{
	if (m_gpuAddrCompressed != DK_GPU_ADDR_INVALID)
	{
		if (m_gpuAddrCompressed)
			gm20b_va_free(m_gpuAddrCompressed);
		m_gpuAddrCompressed = DK_GPU_ADDR_INVALID;
	}

	if (m_gpuAddrGeneric != DK_GPU_ADDR_INVALID)
	{
		if (m_gpuAddrGeneric)
			gm20b_va_free(m_gpuAddrGeneric);
		m_gpuAddrGeneric = DK_GPU_ADDR_INVALID;
	}

	m_gpuAddrPitch = DK_GPU_ADDR_INVALID;

	if (m_cpuAddr)
	{
		m_cpuAddr = nullptr;
		getDevice()->decrNvMapCount();
	}

	if (m_ownedMem)
	{
		gm20b_mem_free(m_ownedMem);
		m_ownedMem = nullptr;
	}
}

DkGpuAddr MemBlock::getGpuAddrForImage(uint32_t offset, uint32_t size, NvKind kind) noexcept
{
	if (kind == NvKind_Pitch)
		return m_gpuAddrPitch + offset;
	if (kind == NvKind_Generic_16BX2)
		return m_gpuAddrGeneric + offset;
	if (gm20b_va_map(m_gpuAddrCompressed + offset, (uint8_t*)m_cpuAddr + offset, size, kind) != GM20B_OK)
		DK_ERROR(DkResult_Fail, "failed to remap memory block for image usage");
	return m_gpuAddrCompressed + offset;
}

DkMemBlock dkMemBlockCreate(DkMemBlockMaker const* maker)
{
	DK_ENTRYPOINT(maker->device);
	DK_DEBUG_SIZE_ALIGN(maker->size, DK_MEMBLOCK_ALIGNMENT);
	DK_DEBUG_DATA_ALIGN(maker->storage, DK_MEMBLOCK_ALIGNMENT);

	DkMemBlock obj = new(maker->device) MemBlock(maker->device);
	DkResult res = obj->initialize(maker->flags, maker->storage, maker->size);
	if (res != DkResult_Success)
	{
		delete obj;
		DK_ERROR(res, "initialization failure");
		return nullptr;
	}
	return obj;
}

void dkMemBlockDestroy(DkMemBlock obj)
{
	DK_ENTRYPOINT(obj);
	delete obj;
}

void* dkMemBlockGetCpuAddr(DkMemBlock obj)
{
	return obj->getCpuAddr();
}

DkGpuAddr dkMemBlockGetGpuAddr(DkMemBlock obj)
{
	return obj->getGpuAddrPitch();
}

uint32_t dkMemBlockGetSize(DkMemBlock obj)
{
	return obj->getSize();
}

DkResult dkMemBlockFlushCpuCache(DkMemBlock obj, uint32_t offset, uint32_t size)
{
	// Memory blocks are uncached.
	__asm__ __volatile__("dsb sy" ::: "memory");
	return DkResult_Success;
}
