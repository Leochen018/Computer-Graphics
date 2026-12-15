#pragma once
#include "Core.h"
#include <d3d12shader.h>          // ID3D12ShaderReflection
#pragma comment(lib, "dxguid.lib") // needed for IID_PPV_ARGS on the reflection interface
#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>

struct ConstantBufferVariable
{
	unsigned int offset;
	unsigned int size;
};

class ConstantBuffer
{
public:
	std::string name;
	std::map<std::string, ConstantBufferVariable > constantBufferData;
	ID3D12Resource* constantBuffer;
	unsigned char* buffer;
	unsigned int cbSizeInBytes;
	unsigned int maxDrawCalls;
	unsigned int offsetIndex;


	void init(Core* core, unsigned int sizeInBytes, unsigned int _maxDrawCalls = 1024)
	{
		cbSizeInBytes = (sizeInBytes + 255) & ~255;
		maxDrawCalls = _maxDrawCalls;
		unsigned int cbSizeInBytesAligned = cbSizeInBytes * maxDrawCalls;
		offsetIndex = 0;
		HRESULT hr;
		D3D12_HEAP_PROPERTIES heapprops = {};
		heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
		heapprops.CreationNodeMask = 1;
		heapprops.VisibleNodeMask = 1;
		D3D12_RESOURCE_DESC cbDesc = {};
		cbDesc.Width = cbSizeInBytesAligned;
		cbDesc.Height = 1;
		cbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		cbDesc.DepthOrArraySize = 1;
		cbDesc.MipLevels = 1;
		cbDesc.SampleDesc.Count = 1;
		cbDesc.SampleDesc.Quality = 0;
		cbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &cbDesc, D3D12_RESOURCE_STATE_GENERIC_READ, NULL,
			IID_PPV_ARGS(&constantBuffer));
		constantBuffer->Map(0, NULL, (void**)&buffer);
	}

	void update(std::string name, void* data)
	{
		ConstantBufferVariable cbVariable = constantBufferData[name];
		unsigned int offset = offsetIndex * cbSizeInBytes;
		memcpy(&buffer[offset + cbVariable.offset], data, cbVariable.size);
	}

	D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const
	{
		return (constantBuffer->GetGPUVirtualAddress() + (offsetIndex * cbSizeInBytes));
	}
	void next()
	{
		offsetIndex++;
		if (offsetIndex >= maxDrawCalls)
		{
			offsetIndex = 0;
		}
	}


};
class Shader
{
	public:
		std::vector<ConstantBuffer> vsConstantBuffers;
		std::vector<ConstantBuffer> psConstantBuffers;
		std::map<std::string, int> textureBindPoints;
		ID3DBlob* vertexShader = nullptr;
		ID3DBlob* pixelShader = nullptr;


		void reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& buffers)
		{
			ID3D12ShaderReflection* reflection;
			D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
			D3D12_SHADER_DESC desc;
			reflection->GetDesc(&desc);

			for (int i = 0; i < desc.ConstantBuffers; i++)
			{
				ConstantBuffer buffer;
				ID3D12ShaderReflectionConstantBuffer* constantBuffer = reflection->GetConstantBufferByIndex(i);
				D3D12_SHADER_BUFFER_DESC cbDesc;
				constantBuffer->GetDesc(&cbDesc);
				buffer.name = cbDesc.Name;
				unsigned int totalSize = 0;
				for (int j = 0; j < cbDesc.Variables; j++)
				{
					ID3D12ShaderReflectionVariable* var = constantBuffer->GetVariableByIndex(j);
					D3D12_SHADER_VARIABLE_DESC vDesc;
					var->GetDesc(&vDesc);
					ConstantBufferVariable bufferVariable;
					bufferVariable.offset = vDesc.StartOffset;
					bufferVariable.size = vDesc.Size;
					buffer.constantBufferData.insert({ vDesc.Name , bufferVariable });
					totalSize += bufferVariable.size;
				}
				buffer.init(core, totalSize);
				buffers.push_back(buffer);

			}
			for (int i = 0; i < desc.BoundResources; i++)
			{
				D3D12_SHADER_INPUT_BIND_DESC bindDesc;
				reflection->GetResourceBindingDesc(i, &bindDesc);
				if (bindDesc.Type == D3D_SIT_TEXTURE)
				{
					textureBindPoints.insert({ bindDesc.Name , bindDesc.BindPoint });
				}
			}
		

		}

		void apply(Core* core)
		{
			for (int i = 0; i < vsConstantBuffers.size(); i++)
			{
				core->getCommandList()->SetGraphicsRootConstantBufferView(0, vsConstantBuffers[i].getGPUAddress());
				vsConstantBuffers[i].next();
			}
			for (int i = 0; i < psConstantBuffers.size(); i++)
			{
				core->getCommandList()->SetGraphicsRootConstantBufferView(1, psConstantBuffers[i].getGPUAddress());
				psConstantBuffers[i].next();
			}
		}
		void updateTexturePS(Core* core, std::string name, int heapOffset) {
			UINT bindPoint = textureBindPoints[name];
			D3D12_GPU_DESCRIPTOR_HANDLE handle = core->srvHeap.gpuHandle;
			handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->srvHeap.incrementSize;
			core->getCommandList()->SetGraphicsRootDescriptorTable(2, handle);
		}
		static std::string readFile(const std::string& filename)
		{
			std::ifstream f(filename);
			std::stringstream buffer;
			buffer << f.rdbuf();
			return buffer.str();
		}
		ID3DBlob* compileShader(const std::string& filename, const char* entry, const char* target)
		{
			std::string source = readFile(filename);
			ID3DBlob* blob = nullptr;
			ID3DBlob* status = nullptr;
			HRESULT hr = D3DCompile(source.c_str(), source.size(), filename.c_str(), NULL, NULL,
				entry, target, 0, 0, &blob, &status);
			if (FAILED(hr))
			{
				const char* msg;
				if (status)
				{
					msg = (char*)status->GetBufferPointer();
				}
				else
				{
					msg = "File not found or empty";
				}
				MessageBoxA(NULL, msg, filename.c_str(), 0);
				exit(0);
			}
			return blob;
		}

		void init(Core* core, const std::string& vsFile, const std::string& psFile)
		{
			vertexShader = compileShader(vsFile, "VS", "vs_5_0");
			pixelShader = compileShader(psFile, "PS", "ps_5_0");
			reflect(core, vertexShader, vsConstantBuffers);
			reflect(core, pixelShader, psConstantBuffers);
		}

};
class ShaderManager
{
public:
	std::map<std::string, Shader*> shaders;
	Shader* load(Core* core, const std::string& name, const std::string& vsFile, const std::string& psFile)
	{
		auto it = shaders.find(name);
		if (it != shaders.end())
		{
			return it->second;             // already compiled: share it
		}
		Shader* shader = new Shader();
		shader->init(core, vsFile, psFile);  // compile + reflect, once
		shaders.insert({ name, shader });
		return shader;
	}

	Shader* find(const std::string& name)
	{
		auto it = shaders.find(name);
		if (it == shaders.end())
		{
			return nullptr;
		}
		return it->second;
	}

	void release()
	{
		for (auto& pair : shaders)
		{
			if (pair.second->vertexShader) pair.second->vertexShader->Release();
			if (pair.second->pixelShader)  pair.second->pixelShader->Release();
			delete pair.second;
		}
		shaders.clear();
	}
};

