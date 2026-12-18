#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "Texture.h"

void Texture::init(Core* core, const std::string& filename, bool srgb)
{
	if (srgb)
	{
		format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	}
	else
	{
		format = DXGI_FORMAT_R8G8B8A8_UNORM;
	}
	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned char* texels = stbi_load(filename.c_str(), &width, &height, &channels, 0);
	
	if (texels == NULL) 
	{
		MessageBoxA(NULL, filename.c_str(), "Texture not found", 0); return;
	}
	if (channels == 3) 
	{
		channels = 4;
		unsigned char* texelsWithAlpha = new unsigned char[width * height * channels];
		for (int i = 0; i < (width * height); i++) {
			texelsWithAlpha[i * 4] = texels[i * 3];
			texelsWithAlpha[(i * 4) + 1] = texels[(i * 3) + 1];
			texelsWithAlpha[(i * 4) + 2] = texels[(i * 3) + 2];
			texelsWithAlpha[(i * 4) + 3] = 255;
		}
		// Initialize texture using width, height, channels, and texelsWithAlpha
		upload(core, width, height, channels, texelsWithAlpha);
		delete[] texelsWithAlpha;
	}
	else {
		// Initialize texture using width, height, channels, and texels
		upload(core, width, height, channels, texels);
	}
	stbi_image_free(texels);
}
void Texture::upload(Core* core, int width, int height, int channels, void* data)
{

	D3D12_HEAP_PROPERTIES heapDesc;
	memset(&heapDesc, 0, sizeof(D3D12_HEAP_PROPERTIES));
	heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;
	D3D12_RESOURCE_DESC textureDesc;
	memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
	textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	textureDesc.Width = width;
	textureDesc.Height = height;
	textureDesc.DepthOrArraySize = 1;
	textureDesc.MipLevels = 1;
	textureDesc.Format = format;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
	core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
		D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&texture));

	D3D12_RESOURCE_DESC desc = texture->GetDesc();
	unsigned long long size;
	D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
	core->device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, NULL, NULL, &size);

	unsigned int alignedWidth = ((width * channels) + 255) & ~255;
	core->uploadResource(texture, data, alignedWidth * height,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);

	//D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
	//D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	//srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	//srvDesc.Format = format;
	//srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	//srvDesc.Texture2D.MipLevels = 1;
	//core->device->CreateShaderResourceView(tex, &srvDesc, srvHandle);
	//heapOffset = core->srvHeap.used - 1;
	heapOffset = createSRV(core);
	
}
int Texture::createSRV(Core* core)
{
	D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Format = format;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = 1;
	core->device->CreateShaderResourceView(texture, &srvDesc, srvHandle);
	return core->srvHeap.used - 1;
}
unsigned int TextureManager::load(Core* core, const std::string& filename, bool srgb)
{
	if (textureID.count(filename) == 0)
	{
		Texture* texture = new Texture();
		texture->init(core, filename,srgb);
		textureList.push_back(texture);
		unsigned int id = static_cast<unsigned int>(textureList.size() - 1);
		textureID.insert({ filename, id });
	}
	return textureID[filename];
}
std::string TextureManager::texturePath(const std::string& modelFile, const std::string& storedName)
{
	std::string folder = modelFile.substr(0, modelFile.find_last_of("/\\") + 1);   // "../Models/TRex/"
	std::string name = storedName.substr(storedName.find_last_of("/\\") + 1);      // "T-rex_Base_Color_alb.png"
	return folder + "Textures/" + name;
}
Texture* TextureManager::find(unsigned int id)
{
	//if (id >= textureList.size())
	//{
	//	return nullptr;
	//}
	return textureList[id];
}

int TextureManager::heapOffset(unsigned int id) 
{
	return textureList[id]->heapOffset;
}

void TextureManager::release()
{
	for (int i = 0; i < textureList.size(); i++)
	{
		if (textureList[i]->texture != nullptr)
		{
			textureList[i]->texture->Release();   // free the GPU memory
		}
		delete textureList[i];            // free the Texture object
	}
	textureList.clear();
	textureID.clear();
}

void TextureArray::init(Core* core, const std::vector<std::string>& filenames, bool srgb)
{
	if (srgb)
	{
		format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	}
	else
	{
		format = DXGI_FORMAT_R8G8B8A8_UNORM;
	}
	const unsigned int count = (unsigned int)filenames.size();
	std::vector<unsigned char*> images(count);
	int width = 0, height = 0;

	for (unsigned int i = 0; i < count; i++)
	{
		int w, h, c;
		images[i] = stbi_load(filenames[i].c_str(), &w, &h, &c, 4);
		if (images[i] == NULL)
		{
			MessageBoxA(NULL, filenames[i].c_str(), "Texture not found", 0);
			return;
		}
		if (i == 0)
		{
			width = w; height = h;
		}
		if (w != width || h != height)
		{
			MessageBoxA(NULL, filenames[i].c_str(), "Array images must be the same size", 0);
			return;
		}
	}
	D3D12_HEAP_PROPERTIES heapDesc = {};
	heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;
	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Width = width;
	desc.Height = height;
	desc.DepthOrArraySize = (UINT16)count;
	desc.MipLevels = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&textureArray));

	//where each slice goes into the upload buffer
	std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(count);
	unsigned long long totalSize = 0;
	core->device->GetCopyableFootprints(&desc, 0, count, 0, footprints.data(), NULL, NULL, &totalSize);

	ID3D12Resource* uploadBuffer = nullptr;
	D3D12_HEAP_PROPERTIES uploadProps = {};
	uploadProps.Type = D3D12_HEAP_TYPE_UPLOAD;
	D3D12_RESOURCE_DESC bufferDesc = {};
	bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	bufferDesc.Width = totalSize;
	bufferDesc.Height = 1;
	bufferDesc.DepthOrArraySize = 1;
	bufferDesc.MipLevels = 1;
	bufferDesc.SampleDesc.Count = 1;
	bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	core->device->CreateCommittedResource(&uploadProps, D3D12_HEAP_FLAG_NONE, &bufferDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&uploadBuffer));

	unsigned char* mapped = nullptr;
	uploadBuffer->Map(0, NULL, (void**)&mapped);
	for (unsigned int i = 0; i < count; i++)
	{
		for (int row = 0; row < height; row++)
		{
			memcpy(mapped + footprints[i].Offset + row * footprints[i].Footprint.RowPitch, images[i] + row * width * 4, width * 4);
		}
		stbi_image_free(images[i]);
	}

	uploadBuffer->Unmap(0, NULL);
	core->resetCommandList();
	for (unsigned int i = 0; i < count; i++)
	{
		D3D12_TEXTURE_COPY_LOCATION src = {};
		src.pResource = uploadBuffer;
		src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		src.PlacedFootprint = footprints[i];
		D3D12_TEXTURE_COPY_LOCATION dst = {};
		dst.pResource = textureArray;
		dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		dst.SubresourceIndex = i;   // slice i
		core->getCommandList()->CopyTextureRegion(&dst, 0, 0, 0, &src, NULL);
	}
	Barrier::add(textureArray, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, core->getCommandList());
	core->runCommandList();
	core->flushGraphicsQueue();
	uploadBuffer->Release();

	D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Format = format;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
	srvDesc.Texture2DArray.MipLevels = 1;
	srvDesc.Texture2DArray.FirstArraySlice = 0;
	srvDesc.Texture2DArray.ArraySize = count;
	core->device->CreateShaderResourceView(textureArray, &srvDesc, srvHandle);
	heapOffset = core->srvHeap.used - 1;
}
	

void TextureArray::release()
{
	if (textureArray != nullptr)
	{
		textureArray->Release();
		textureArray = nullptr;
	}
}