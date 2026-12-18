#pragma once
#include "Core.h"
#include <string>
#include <vector>
#include <unordered_map>
class Texture
{
public:
    ID3D12Resource* texture = nullptr;
    int heapOffset = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;   // remembered for extra SRVs
    void init(Core* core, const std::string& filename, bool srgb= true);
    void upload(Core* core, int width, int height, int channels, void* data);
    int createSRV(Core* core);
};
class TextureManager
{
public:
    std::vector<Texture*> textureList;
    std::unordered_map<std::string, unsigned int> textureID;

    static std::string texturePath(const std::string& modelFile, const std::string& storedName); // finds the texture path instead of hard
    unsigned int load(Core* core, const std::string& filename, bool srgb = true);
    Texture* find(unsigned int id);
    int heapOffset(unsigned int id);
    void release();
};
class TextureArray
{
public:
    ID3D12Resource* textureArray = nullptr;
    int heapOffset = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    void init(Core* core, const std::vector<std::string>& filenames, bool srgb = true);
    void release();

};

//gpu manager

//upload heap , very slow