#pragma once
#include "input.hpp"
#include <windows.h>
#include <filesystem>
#include <fstream>

namespace osdey {
inline std::vector<Phrase> readPhrases(std::istream& file,bool* valid = nullptr) {
    if (valid) *valid = false;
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
    if (valid) *valid = file.eof() && !file.bad();
    return list;
}
inline std::optional<std::vector<std::wstring>> readSymbols(std::istream& file) {
    bool valid = false;
    const auto entries = readPhrases(file,&valid);
    if (!valid) return {};
    std::vector<std::wstring> symbols;
    for (const auto& entry : entries) {
        if (entry.immediate) return {};
        symbols.push_back(entry.text);
    }
    return symbols;
}

inline void loadSymbols(Editor& editor) {
    if (auto base = _wgetenv(L"LOCALAPPDATA")) {
        const auto path = std::filesystem::path(base)/"OSDey"/"symbols.tsv";
        std::error_code ec;
        if (std::filesystem::file_size(path,ec)>1024 || ec) return;
        std::ifstream file(path,std::ios::binary);
        if (auto symbols = readSymbols(file)) editor.setSymbols(std::move(*symbols));
    }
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
