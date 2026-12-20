#pragma once
#include "input.hpp"
#include <windows.h>
#include <filesystem>
#include <fstream>

namespace osdey {
inline std::vector<Phrase> readPhrases(std::istream& file) {
    std::vector<Phrase> list;
    std::string line;
    while (std::getline(file,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        if (line.size()<3 || line.size()>434 || line[1]!='\t' ||
            (line[0]!='I' && line[0]!='S') || list.size()>=100) return {};
        wchar_t value[144];
        const auto n = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line.data()+2,int(line.size()-2),value,144);
        if (!n) return {};
        std::wstring text(value,n);
        for (auto c:text) if (c<32 || (c>=127 && c<=159)) return {};
        list.push_back({text,line[0]=='S'});
    }
    return list;
}
inline std::vector<Phrase> loadPhrases() {
    if (auto base = _wgetenv(L"LOCALAPPDATA")) {
        auto path = std::filesystem::path(base)/"OSDey"/"phrases.tsv";
        std::error_code ec;
        if (std::filesystem::exists(path,ec)) {
            if (std::filesystem::file_size(path,ec)>50000 || ec) return {};
            std::ifstream file(path,std::ios::binary);
            return readPhrases(file);
        }
    }
    return {{L"うん"},{L"おお！"},{L"なるほど"},{L"ありがとう！"},{L"ちょっと待って"},{L"お疲れさま！"}};
}
}
