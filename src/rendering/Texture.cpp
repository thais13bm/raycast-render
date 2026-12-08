#define STB_IMAGE_IMPLEMENTATION
#include "Texture.h"
#include <stb_image.h>
#include <stdexcept>

TextureMatrix TextureLoader::load(const std::string& path){
    int width=0,height=0,channels=0;
    stbi_uc* pixels=stbi_load(path.c_str(),&width,&height,&channels,3);
    if(!pixels) throw std::runtime_error("Nao abriu textura: "+path);

    TextureMatrix texture(static_cast<std::size_t>(height),
                          std::vector<Color>(static_cast<std::size_t>(width)));
    for(int y=0;y<height;++y){
        for(int x=0;x<width;++x){
            const stbi_uc* pixel=pixels+3*(y*width+x);
            texture[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
                Color(pixel[0]/255.f,pixel[1]/255.f,pixel[2]/255.f);
        }
    }
    stbi_image_free(pixels);
    return texture;
}