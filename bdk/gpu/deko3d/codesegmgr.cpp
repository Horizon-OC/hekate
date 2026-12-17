#include "codesegmgr.h"
#include "dk_device.h"

using namespace dk::detail;

// Code memory blocks run from the heap's own mapping, all of which is within
// 32 bits of the segment base. There's nothing to allocate.
DkResult CodeSegMgr::initialize()
{
	m_segmentIova = s_segmentBase;
	return DkResult_Success;
}

void CodeSegMgr::cleanup()
{
}
