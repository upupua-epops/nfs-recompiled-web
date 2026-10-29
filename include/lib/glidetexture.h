#ifndef LIB_GLIDETEXTURE_H
#define LIB_GLIDETEXTURE_H
#include <algorithm>
#include <cmath>

// Glide's first texel center is 0.5 after scaling s/w by textureWidth/256.
// Keep the exact sampling coordinate/weight expressions shared with GLSL.
#define NFS_TEXTURE_FIRST_BODY return floor(coordinate-0.5);
#define NFS_TEXTURE_WEIGHT_BODY return (coordinate-0.5)-floor(coordinate-0.5);
#define NFS_TEXTURE_STRING_IMPL(x) #x
#define NFS_TEXTURE_STRING(x) NFS_TEXTURE_STRING_IMPL(x)
#define NFS_TEXTURE_SAMPLING_GLSL \
    "float textureFirst(float coordinate) {" NFS_TEXTURE_STRING(NFS_TEXTURE_FIRST_BODY) "}" \
    "float textureWeight(float coordinate) {" NFS_TEXTURE_STRING(NFS_TEXTURE_WEIGHT_BODY) "}"

namespace win32 {
inline float textureFirst(float coordinate) {
    auto floor=[](float x){return std::floor(x);};
    NFS_TEXTURE_FIRST_BODY
}
inline float textureWeight(float coordinate) {
    auto floor=[](float x){return std::floor(x);};
    NFS_TEXTURE_WEIGHT_BODY
}
// Pure reference for the shader's level-zero sampler; not a software renderer.
template<class Fetch>
float glideBilinear(float s,float t,unsigned width,bool wrap,Fetch fetch) {
    const int x=int(textureFirst(s)),y=int(textureFirst(t));
    const float a=textureWeight(s),b=textureWeight(t);
    auto index=[=](int n){return wrap ? (n%int(width)+int(width))%int(width) : std::clamp(n,0,int(width)-1);};
    auto value=[&](int u,int v){return fetch(index(u),index(v));};
    const float top=value(x,y)*(1-a)+value(x+1,y)*a;
    const float bottom=value(x,y+1)*(1-a)+value(x+1,y+1)*a;
    return top*(1-b)+bottom*b;
}
}
#endif
