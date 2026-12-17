#pragma once
#include "dk_private.h"

namespace dk::detail
{
	class CodeSegMgr : public ObjBase
	{
		static constexpr uint64_t s_segmentBase = 0x100000; // The driver's mapping of its heap.
		DkGpuAddr m_segmentIova;

	public:
		constexpr CodeSegMgr(DkDevice device) noexcept : ObjBase{device},
			m_segmentIova{}
		{ }

		DkResult initialize() noexcept;
		void cleanup() noexcept;

		constexpr DkGpuAddr getBase() const noexcept { return m_segmentIova; }
		constexpr uint32_t calcOffset(DkGpuAddr addr) const noexcept
		{
			return uint32_t(addr - m_segmentIova);
		}
	};
}
