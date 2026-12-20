#include "mozc.hpp"
#include "osc.hpp"
#include <filesystem>
#include <fstream>

namespace osdey {
namespace fs = std::filesystem;
namespace {
fs::path runtime(const fs::path& root) {
    std::error_code ec;
    auto local = root / "mozc" / "node.exe";
    if (fs::is_regular_file(local,ec)) return local;
    if (auto pf = _wgetenv(L"ProgramFiles")) {
        auto installed = fs::path(pf) / "nodejs" / "node.exe";
        if (installed.is_absolute() && fs::is_regular_file(installed,ec)) return installed;
    }
    // Build tree only. Never installed or included in a package.
    std::ifstream config(root / "node-local.txt");
    std::string s;
    if (std::getline(config,s)) {
        auto node = fs::u8path(s);
        if (node.is_absolute() && node.filename() == "node.exe" && fs::is_regular_file(node,ec)) return node;
    }
    return {};
}

std::vector<std::wstring> decode(const std::string& bytes) {
    std::vector<std::wstring> out;
    size_t start = 0;
    while (start < bytes.size() && out.size() < 32) {
        auto end = bytes.find_first_of("\t\r\n",start);
        if (end == bytes.npos || end == start) break;
        wchar_t value[144];
        int n = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data()+start,
                                    int(end-start),value,144);
        if (n) out.emplace_back(value,n);
        start = end+1;
    }
    return out;
}
}

Mozc::Mozc(bool enabled) {
    if (!enabled) return;
    wchar_t exe[32768];
    auto len = GetModuleFileNameW(nullptr,exe,32768);
    if (!len || len >= 32768) return;
    auto root = fs::path(exe).parent_path();
    auto node = runtime(root);
    if (node.empty()) return;
    auto dir = root / "mozc";
    std::wstring cmd = L"\"" + node.wstring() + L"\" --no-addons mozc.cjs";
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE in{},out{};
    HANDLE errors = CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ | FILE_SHARE_WRITE,
                                &sa,OPEN_EXISTING,0,nullptr);
    if (errors != INVALID_HANDLE_VALUE && CreatePipe(&in,&request,&sa,4096) && CreatePipe(&reply,&out,&sa,32768)) {
        // Inherit only the worker's pipe ends, never the manager's input pipe.
        STARTUPINFOEXW si{};
        si.StartupInfo.cb = sizeof(si);
        si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        si.StartupInfo.hStdInput = in;
        si.StartupInfo.hStdOutput = out;
        si.StartupInfo.hStdError = errors;
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr,1,0,&size);
        std::vector<unsigned char> storage(size);
        si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        if (InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&size)) {
            HANDLE handles[]{in,out,errors};
            PROCESS_INFORMATION pi{};
            if (UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                    handles,sizeof(handles),nullptr,nullptr) &&
                CreateProcessW(node.c_str(),cmd.data(),nullptr,nullptr,TRUE,
                    CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,nullptr,dir.c_str(),&si.StartupInfo,&pi)) {
                child = pi.hProcess;
                CloseHandle(pi.hThread);
            }
            DeleteProcThreadAttributeList(si.lpAttributeList);
        }
    }
    if (errors != INVALID_HANDLE_VALUE) CloseHandle(errors);
    if (in) CloseHandle(in);
    if (out) CloseHandle(out);
    if (!child) close();
}

void Mozc::close() {
    if (request) CloseHandle(request);
    if (reply) CloseHandle(reply);
    if (child) {
        if (WaitForSingleObject(child,0) == WAIT_TIMEOUT) TerminateProcess(child,1);
        CloseHandle(child);
    }
    child = request = reply = nullptr;
}

void Mozc::update(Buffer& b) {
    if (!child) return;
    const auto now = Buffer::Clock::now();
    DWORD n = 0;
    if (WaitForSingleObject(child,0) != WAIT_TIMEOUT ||
        !PeekNamedPipe(reply,nullptr,0,nullptr,&n,nullptr) || (waiting && now >= limit))
        return close();
    if (n) {
        char chunk[32768];
        DWORD read;
        if (!waiting || n > sizeof(chunk) || !ReadFile(reply,chunk,n,&read,nullptr) ||
            bytes.size()+read > sizeof(chunk)) return close();
        bytes.append(chunk,read);
        if (bytes.find('\n') != bytes.npos) {
            if (bytes.back() != '\n' || bytes.find('\n') != bytes.size()-1) return close();
            b.accept(id,decode(bytes));
            bytes.clear();
            waiting = false;
        }
    }
    if (!waiting && now >= b.due) {
        const auto line = utf8(b.kana()) + "\n";
        b.due = Buffer::Clock::time_point::max();
        if (line.size() > 512 || !WriteFile(request,line.data(),DWORD(line.size()),&n,nullptr)
            || n != line.size()) return close();
        waiting = true;
        id = b.revision;
        limit = now + std::chrono::seconds(5);
    }
}
}
