#include "dk_device.h"
#include "dk_queue.h"

using namespace dk::detail;

void Device::checkQueueErrors() noexcept
{
	MutexHolder m{m_queueTableMutex};
	for (unsigned i = 0; i < s_numQueues; i ++)
	{
		DkQueue q = m_queueTable[i];
		if (q) q->checkError();
	}
}

bool Queue::checkError()
{
	if (m_state == Error)
		return true;
	if (gm20b_channel_wait_fence(&m_gpuChannel, m_gpuChannel.seq, 0) != GM20B_ERR_FAULT)
		return false;

	// Enter error state - update the semaphore with the most recent value so that any users
	// who are waiting for work in this failed queue to complete are allowed to end the wait
	m_state = Error;
	getDevice()->getSemaphoreCpuAddr(m_id)->sequence = getDevice()->getSemaphoreValue(m_id);
	return true;
}
