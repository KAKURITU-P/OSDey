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
    const OverlayCard compact{false,L"練習",L"→ 即送テスト"};
    const auto card = render(L"JP",L"うん",L"きょうは",nullptr,{},&compact);
    if (card.size()!=size_t(cardWidth*height) || card.front()!=0 || card.back()!=0 ||
        (card[cardWidth/2]>>24)!=255) return 6;
    auto lit = [&](int left,int top,int right,int bottom) {
        for (int y=top;y<bottom;++y)
            for (int x=left;x<right;++x)
                if ((card[y*cardWidth+x]&0xff)>100) return true;
        return false;
    };
    if (!lit(20,8,116,44) || !lit(122,8,cardWidth-20,44) ||
        !lit(20,46,cardWidth-186,104) || !lit(cardWidth-178,46,cardWidth-20,104) ||
        !lit(20,132,cardWidth-20,164)) return 7;
    auto* frame = textures.upload(card,height,cardWidth);
    if (!frame) return 8;
    const OverlayCard minimal{true,L"投稿オン",{}};
    const auto brief = render(L"JP",L"",L"きょうは",nullptr,{},&minimal);
    if (!textures.upload(brief,minimalHeight,cardWidth)) return 9;
    const auto full = render(L"JP",L"うん",std::wstring(40,L'あ'),&neighbors,{},&compact);
    if (full.size()!=size_t(width*fullHeight) || full.front()!=0 ||
        full[width/2]!=card[cardWidth/2] ||
        (full[130*width+22]&0xff)<= (full[70*width+22]&0xff)) return 10;
    if (!textures.upload(full,fullHeight,width)) return 11;
}
