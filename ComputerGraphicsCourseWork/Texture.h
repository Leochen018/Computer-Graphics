#pragma once
#include "Core.h"
#include <string>
#include <map>
class Texture
{
public:
    ID3D12Resource* tex;
    int heapOffset;
    void init(Core* core, std::string filename);
    void upload(Core* core, int width, int height, int channels, void* data);
};
class TextureManager
{
public:

};


//gpu manager

//upload heap , very slow