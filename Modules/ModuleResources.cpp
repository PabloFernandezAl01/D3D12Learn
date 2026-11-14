#include "Globals.h"
#include "ModuleResources.h"
#include "D3D12Module.h"

ModuleResources::ModuleResources(const D3D12Module* d3d12) : d3d12(d3d12) {};

ComPtr<ID3D12Resource> ModuleResources::CreateUploadBuffer(const void* data, size_t bufferSize)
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

void ModuleResources::CreateDefaultBuffer()
{

}
