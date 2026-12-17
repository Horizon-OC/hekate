#include "dk_fence.h"
#include "dk_device.h"

DkResult DkFence::wait(s32 timeout_us)
{
	if (m_type != DkFence::Internal)
		return DkResult_Success;

	uint32_t start = get_tmr_us();
	while (!internalPoll())
	{
		if (timeout_us == 0)
			return DkResult_Timeout;

		// A queue that faults signals its fences, so this ends the loop.
		m_internal.m_device->checkQueueErrors();
		if (internalPoll())
			break;

		uint32_t elapsed = get_tmr_us() - start;
		if (timeout_us > 0 && elapsed >= uint32_t(timeout_us))
			return DkResult_Timeout;
		if (timeout_us < 0 && elapsed > 5000000)
			return DkResult_Fail; // The GPU hung without faulting.
	}

	// Write back L2, so the CPU sees what was rendered.
	gm20b_mem_flush();
	return DkResult_Success;
}

DkResult dkFenceWait(DkFence* obj, int64_t timeout_ns)
{
	if (obj->m_type == DkFence::Internal)
		DK_ENTRYPOINT(obj->m_internal.m_device);

	s32 timeout_us = -1;
	if (timeout_ns >= 0)
		timeout_us = timeout_ns / 1000;
	return obj->wait(timeout_us);
}

void dkFenceImport(DkFence* obj, uint32_t id, uint32_t value) {
	// There are no syncpoints.
	dk::detail::RaiseError(DkResult_NotImplemented);
}
