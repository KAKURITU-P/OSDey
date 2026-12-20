#include "texture.hpp"
#include <algorithm>
using namespace osdey;
int main() {
    OverlayTexture textures;
    if (!textures.init(-1,true)) return 1;
    Neighbors neighbors{L"操作",L"か行"};
    for (int rows : {height,fullHeight,height}) {
        ID3D11Texture2D* pair[2]{};
        for (int i=0; i<60; ++i) {
            auto& pixels = render(L"JP",i%2 ? L"あ行" : L"か行",L"今日は",rows==height ? nullptr : &neighbors);
            if (std::all_of(pixels.begin(),pixels.end(),[](auto p){return p == 0xff000000u;})) return 2;
            auto t = textures.upload(pixels,rows);
            if (!t || (i>=2 && t!=pair[i%2])) return 3;
            pair[i%2] = t;
        }
        if (pair[0]==pair[1]) return 4;
    }
}
