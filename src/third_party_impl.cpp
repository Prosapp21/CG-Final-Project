// The only file that compiles the tinygltf and stb implementations.
// tiny_gltf.h includes stb_image.h and stb_image_write.h itself.
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>
