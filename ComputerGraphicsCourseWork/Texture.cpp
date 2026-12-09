#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

class Texture
{
public:
	ID3D12Resource* tex;
	int heapOffset;
};