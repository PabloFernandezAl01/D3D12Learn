#include "Globals.h"
#include "ModuleResources.h"
#include "D3D12Module.h"
#include "DirectXTex.h"

#include <filesystem>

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

	mCommandAllocator->SetName(L"Module Resources Command Allocator");

	// 2.- Create the command list
	if (FAILED((d3d12->getDevice()->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, mCommandAllocator.Get(), nullptr, IID_PPV_ARGS(&mCommandList)))))
		return false;

	mCommandList->SetName(L"Module Resources Command List");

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

ComPtr<ID3D12Resource> ModuleResources::CreateUploadBuffer(const void* data, size_t bufferSize, const std::wstring& resourceName) const
{
	// 1.- Create the buffer
	ComPtr<ID3D12Resource> buffer{};

	// 2.- Describe the buffer
	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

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
		IID_PPV_ARGS(&buffer)
	)))
		return nullptr;

	buffer->SetName(resourceName.c_str());

	// 5.- Map the buffer: get a CPU pointer to its memory
	CD3DX12_RANGE readRange(0, 0); // We won't read from it, so range is (0,0)
	BYTE* bufferPtr = nullptr;
	if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&bufferPtr))))
		return nullptr;

	// 6.- Copy our application data into the CPU buffer
	memcpy(bufferPtr, data, bufferSize);

	// 7.- Unmap the buffer (invalidate the pointer)
	buffer->Unmap(0, nullptr);

	// 8.- Return the UPLOAD buffer
	return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::CreateDefaultBuffer(const void* data, size_t bufferSize, const std::wstring& resourceName) const
{
	// A) CREATE DEFAULT BUFFER (DEFAULT TYPE)

		// 1.- Create the buffer
		ComPtr<ID3D12Resource> defaultBuffer{};

		// 2.- Describe the buffer
		D3D12_RESOURCE_DESC defaultBufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

		// 3.- Specify DEFAULT heap properties
		CD3DX12_HEAP_PROPERTIES defaultHeapProps(D3D12_HEAP_TYPE_DEFAULT);

		// 4.- Create the resource
		if (FAILED(d3d12->getDevice()->CreateCommittedResource(
			&defaultHeapProps, 
			D3D12_HEAP_FLAG_NONE, 
			&defaultBufferDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, 
			nullptr, 
			IID_PPV_ARGS(&defaultBuffer)
		)))
			return nullptr;

		defaultBuffer->SetName(resourceName.c_str());

	// B) CREATE STAGING BUFFER (UPLOAD TYPE)
	ComPtr<ID3D12Resource> stagingBuffer = CreateUploadBuffer(data, bufferSize, resourceName + L" Staging Buffer");
	if (!stagingBuffer)
		return nullptr;

	// C) ADD A GPU COMMAND TO COPY THE STATING BUFFER INTO THE DEFAULT BUFFER

		// 1.- Reset command allocator
		if (FAILED(mCommandAllocator->Reset()))
			return nullptr;

		// 2.- Reset command list
		if (FAILED(mCommandList->Reset(mCommandAllocator.Get(), nullptr)))
			return nullptr;

		// 3.- Record the copy
		mCommandList->CopyResource(defaultBuffer.Get(), stagingBuffer.Get());

		// 4.- Close the command list
		if (FAILED(mCommandList->Close()))
			return nullptr;

		// 5.- Execute the command
		ID3D12CommandList* lists[] = { mCommandList.Get() };
		d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

		// 6.- Wait for the GPU to finish the copy
		if (!d3d12->flush())
			return nullptr;

	return defaultBuffer;
}

ComPtr<ID3D12Resource> ModuleResources::CreateTextureFromFile(const std::wstring& filePath, const std::wstring& resourceName) const
{
	DirectX::ScratchImage image;

	// 1.- Substract the extension to determine the format
	std::wstring ext = std::filesystem::path(filePath).extension();

	// 2.- Load the texture with the correct format
	HRESULT hr;
	if (_wcsicmp(ext.c_str(), L".dds") == 0)
	{
		hr = LoadFromDDSFile(filePath.c_str(), DDS_FLAGS_NONE, nullptr, image);
	}
	else if (_wcsicmp(ext.c_str(), L".tga") == 0)
	{
		hr = LoadFromTGAFile(filePath.c_str(), nullptr, image);
	}
	else
		hr = LoadFromWICFile(filePath.c_str(), WIC_FLAGS_NONE, nullptr, image);

	if (FAILED(hr))
		return nullptr;

	// 3.- Generate mipmaps
	if (image.GetMetadata().mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
	{
		DirectX::ScratchImage mipChain;
		if (SUCCEEDED(DirectX::GenerateMipMaps
		(
			image.GetImages(), 
			image.GetImageCount(), 
			image.GetMetadata(), 
			DirectX::TEX_FILTER_DEFAULT,
			0, 
			mipChain)
		))
			image = std::move(mipChain);
	}

	// 4.- Create the texture in the DEFAULT heap
	ComPtr<ID3D12Resource> texture;
	if (FAILED(CreateTexture(d3d12->getDevice(), image.GetMetadata(), texture.GetAddressOf())))
		return nullptr;

	texture->SetName(resourceName.c_str());

	// 5.- Ensure that the subresources data to map to the staging buffer follows the copy footprint rules
	std::vector<D3D12_SUBRESOURCE_DATA> subResources;
	if (FAILED(PrepareUpload
	(
		d3d12->getDevice(),
		image.GetImages(),
		image.GetImageCount(),
		image.GetMetadata(),
		subResources
	)))
	{
		return nullptr;
	}

	// 6.- Create the STAGING BUFFER
	ComPtr<ID3D12Resource> stagingBuffer;

	const UINT numSubresources = static_cast<UINT>(subResources.size());
	const UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, numSubresources);
	CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);

	if (FAILED(d3d12->getDevice()->CreateCommittedResource
	(
		&uploadHeap,
		D3D12_HEAP_FLAG_NONE,
		&bufferDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&stagingBuffer)
	)))
	{
		return nullptr;
	}

	stagingBuffer->SetName((resourceName + L" Staging Buffer").c_str());

	// 7.- Two steps in one call:
		// A.- Copies the texture data to the staging buffer (Map & UnMap)
		// B.- Records the copy from the STAGING buffer to the DEFAULT buffer (CopyTextureRegion)

		// 7.1.- Reset command allocator
		mCommandAllocator->Reset();

		// 7.2.- Reset command list
		mCommandList->Reset(mCommandAllocator.Get(), nullptr);

		// 7.3 - Record the copy
		UINT64 error = UpdateSubresources(mCommandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0, numSubresources, subResources.data());
		if (error == 0)
		{
			mCommandList->Close();
			return nullptr;
		}

		// 7.4 - Create a resource barrier to make the transition of the texture to COPY_DEST to PIXEL_SHADER_RESOURCE
		CD3DX12_RESOURCE_BARRIER textureBarrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		mCommandList->ResourceBarrier(1, &textureBarrier);

		// 7.4.- Close the command list
		mCommandList->Close();

		// 7.5.- Execute the command
		ID3D12CommandList* lists[] = { mCommandList.Get() };
		d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

		// 7.6.- Wait for the GPU to finish the copy
		if (!d3d12->flush())
			return nullptr;


	return texture;
}
