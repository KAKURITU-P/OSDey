#include "texture.hpp"
#include <algorithm>
using namespace osdey;
int main() {
    Neighbors examples{L"きょう",L"京"};
    auto& preview = render(L"JP   POST",L"今日",std::wstring(40,L'あ'),&examples,L"きょう");
    auto painted = [&](int top,int bottom) {
        return std::any_of(preview.begin()+width*top,preview.begin()+width*bottom,
                           [](auto p){return p != 0xff000000u;});
    };
    if (!painted(216,245) || !painted(248,280) || !painted(280,312)) return 5;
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
