#pragma once
#include "Core.h"
#include <string>
#include <vector>
#include <unordered_map>
class Texture
{
public:
    ID3D12Resource* tex = nullptr;
    int heapOffset = 0;
    void init(Core* core, const std::string& filename);
    void upload(Core* core, int width, int height, int channels, void* data);
};
class TextureManager
{
public:
    std::vector<Texture*> textureList;
    std::unordered_map<std::string, unsigned int> textureID;

    unsigned int load(Core* core, const std::string& filename);
    static std::string texturePath(const std::string& modelFile, const std::string& storedName); // finds the texture path instead of hard coding 
    Texture* find(unsigned int id);
    int heapOffset(unsigned int id);
    void release();
};


//gpu manager

//upload heap , very slow