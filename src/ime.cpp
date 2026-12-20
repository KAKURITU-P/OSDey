#include <windows.h>
#include <imm.h>
#include <iostream>

// Capability check only. Never change the active layout or attach to another window.
int main() {
    HKL layout = GetKeyboardLayout(0);
    if (PRIMARYLANGID(LOWORD(reinterpret_cast<ULONG_PTR>(layout))) != LANG_JAPANESE) {
        std::cout << "SKIP: current thread has no Japanese layout\n";
        return 2;
    }
    HIMC ctx = ImmCreateContext();
    if (!ctx) return 3;
    const DWORD bytes = ImmGetConversionListW(layout, ctx, L"にほん", nullptr, 0, GCL_CONVERSION);
    ImmDestroyContext(ctx);
    std::cout << "ImmGetConversionListW required bytes: " << bytes << '\n';
    return bytes ? 0 : 1;
}
