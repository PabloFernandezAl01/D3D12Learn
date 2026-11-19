#include "Globals.h"
#include "ModuleResources.h"
#include "D3D12Module.h"

ModuleResources::ModuleResources(D3D12Module* d3d12) : d3d12(d3d12) {};

bool ModuleResources::init()
{
	/*
	* IMPORTANT!
	* A dedicated command allocator and command list keep resource uploads separate
	* from frame command recording. They still submit work to the shared DIRECT queue,
	* so flush() waits for the upload and all earlier work on that queue, including
	* any pending rendering. Each completed upload allows this allocator to be reused.
	*/

	// 1.- Create the command allocator
	if (FAILED((d3d12->getDevice()->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&mCommandAllocator)))))
		return false;

	// 2.- Create the command list
	if (FAILED((d3d12->getDevice()->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, mCommandAllocator.Get(), nullptr, IID_PPV_ARGS(&mCommandList)))))
		return false;

	// 3.- Close the command list for now
	if (FAILED((mCommandList->Close())))
		return false;

	return true;
}

bool ModuleResources::cleanUp()
{
	mCommandList.Reset();
	mCommandAllocator.Reset();

	return true;
}

ComPtr<ID3D12Resource> ModuleResources::CreateUploadBuffer(const void* data, size_t bufferSize) const
{
	// 1.- Create the buffer
	ComPtr<ID3D12Resource> buffer{};

	// 2.- Describe the buffer
	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

	// 3.- Specify UPLOAD heap properties
	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

	// 4.- Create the resource
	d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));

	// 5.- Map the buffer: get a CPU pointer to its memory
	CD3DX12_RANGE readRange(0, 0); // We won't read from it, so range is (0,0)
	BYTE* bufferPtr = nullptr;
	buffer->Map(0, &readRange, reinterpret_cast<void**>(&bufferPtr));

	// 6.- Copy our application data into the CPU buffer
	memcpy(bufferPtr, data, bufferSize);

	// 7.- Unmap the buffer (invalidate the pointer)
	buffer->Unmap(0, nullptr);

	// 8.- Return the UPLOAD buffer
	return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::CreateDefaultBuffer(const void* data, size_t bufferSize) const
{
	// A) CREATE DEFAULT BUFFER (DEFAULT TYPE)

		// 1.- Create the buffer
		ComPtr<ID3D12Resource> defaultBuffer{};

		// 2.- Describe the buffer
		D3D12_RESOURCE_DESC defaultBufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

		// 3.- Specify DEFAULT heap properties
		CD3DX12_HEAP_PROPERTIES defaultHeapProps(D3D12_HEAP_TYPE_DEFAULT);

		// 4.- Create the resource
		d3d12->getDevice()->CreateCommittedResource(&defaultHeapProps, D3D12_HEAP_FLAG_NONE, &defaultBufferDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&defaultBuffer));

	// B) CREATE STAGING BUFFER (UPLOAD TYPE)
	ComPtr<ID3D12Resource> stagingBuffer = CreateUploadBuffer(data, bufferSize);

	// C) ADD A GPU COMMAND TO COPY THE STATING BUFFER INTO THE DEFAULT BUFFER

		// 1.- Reset command allocator
		mCommandAllocator->Reset();

		// 2.- Reset command list
		mCommandList->Reset(mCommandAllocator.Get(), nullptr);

		// 3.- Record the copy
		mCommandList->CopyResource(defaultBuffer.Get(), stagingBuffer.Get());

		// 4.- Close the command list
		mCommandList->Close();

		// 5.- Execute the command
		ID3D12CommandList* lists[] = { mCommandList.Get() };
		d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

		// 6.- Wait for the GPU to finish the copy
		d3d12->flush();

	return defaultBuffer;
}
