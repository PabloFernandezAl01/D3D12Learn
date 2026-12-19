#include "Globals.h"
#include "ModuleRingBuffer.h"
#include "D3D12Module.h"

namespace
{
	constexpr size_t totalSize = 10 * 1024 * 1024; // 10MB
}

ModuleRingBuffer::ModuleRingBuffer(D3D12Module* d3d12) : d3d12(d3d12) {}

bool ModuleRingBuffer::init()
{
	// 1.- Buffer size should be a multiple of 256
	assert(totalSize % 256 == 0);

	// 2.- Describe the buffer
	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(totalSize);

	// 3.- Specify UPLOAD heap properties
	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

	// 4.- Create the resource
	if (FAILED(d3d12->getDevice()->CreateCommittedResource
	(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&desc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&ringBuffer)
	)))
		return false;

	ringBuffer->SetName(L"Ring Buffer");

	// 5.- Map the buffer: get a CPU pointer to its memory
	CD3DX12_RANGE readRange(0, 0); // We won't read from it, so range is (0,0)
	if (FAILED(ringBuffer->Map(0, &readRange, reinterpret_cast<void**>(&ringBufferPtr))))
		return false;

    return true;
}

bool ModuleRingBuffer::cleanUp()
{
	// Unmap the buffer (invalidate the pointer)
	ringBuffer->Unmap(0, nullptr);

    return true;
}

void ModuleRingBuffer::preRender()
{
	reclaimMemory(allocatedMemoryPerBackBuffer[d3d12->getBackBufferIndex()]);
}

D3D12_GPU_VIRTUAL_ADDRESS ModuleRingBuffer::allocBuffer(const void* data, size_t dataSize)
{
	if (dataSize == 0 || dataSize > totalSize)
		return 0;

	size_t alignedSize = alignUp(dataSize, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
	D3D12_GPU_VIRTUAL_ADDRESS address{};
	const size_t previousAllocatedMemory = totalAllocatedMemory;

	if (head == tail)
	{
		// 1.- Handle first allocation in the buffer
		if (totalAllocatedMemory == 0 && dataSize <= totalSize)
		{
			head = 0;
			tail = 0;

			memcpy(ringBufferPtr, data, dataSize);
			address = ringBuffer->GetGPUVirtualAddress();

			head += alignedSize;
			totalAllocatedMemory += alignedSize;

			if (head >= totalSize)
				head = 0;
		}
		// else -> Out of memory (return 0 or empty GPU address)
	}
	// 2.- HEAD > TAIL CASE
	else if (head > tail)
	{
		// 2.1 - Space left, we don't have to jump to the start of the buffer
		if (alignedSize <= totalSize - head)
		{
			memcpy(ringBufferPtr + head, data, dataSize);
			address = ringBuffer->GetGPUVirtualAddress() + head;

			head += alignedSize;
			totalAllocatedMemory += alignedSize;

			if (head >= totalSize)
				head = 0;
		}
		// 2.2 - No Space left, we need to jump to the start of the buffer
		else if (alignedSize <= tail)
		{
			totalAllocatedMemory += totalSize - head;
			head = 0;

			memcpy(ringBufferPtr, data, dataSize);
			address = ringBuffer->GetGPUVirtualAddress();

			head += alignedSize;
			totalAllocatedMemory += alignedSize;

			if (head >= totalSize)
				head = 0;
		}
		// 2.3 No possible allocation TODO: LOG a WARNING
		else {}
	}
	// 3.- HEAD < TAIL CASE
	else if (head < tail)
	{
		// 3.1 There is enough space between tail and head
		if (alignedSize <= tail - head)
		{
			memcpy(ringBufferPtr + head, data, dataSize);
			address = ringBuffer->GetGPUVirtualAddress() + head;

			head += alignedSize;
			totalAllocatedMemory += alignedSize;
		}
		// 3.2 No possible allocation TODO: LOG a WARNING
		else {}
	}

	// Track all bytes consumed this frame, including memory discarded at wrap-around.
	allocatedMemoryPerBackBuffer[d3d12->getBackBufferIndex()] += totalAllocatedMemory - previousAllocatedMemory;

	return address;
}

void ModuleRingBuffer::reclaimMemory(size_t sizeToReclaim)
{
	if (sizeToReclaim == 0 || sizeToReclaim > totalSize)
		return;

	assert(sizeToReclaim <= totalAllocatedMemory);

	size_t alignedSizeToReclaim = alignUp(sizeToReclaim, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);

	tail = (tail + alignedSizeToReclaim) % totalSize;
	totalAllocatedMemory -= alignedSizeToReclaim;
	allocatedMemoryPerBackBuffer[d3d12->getBackBufferIndex()] = 0;
}