// HKETA_CPP_SYMBOLS — 26 個非 ui .kt 檔已刪走，25 個 api 決策模組全部喺 C++17。
// 呢個表係「邊個 Kotlin 符號由邊個 C++ 模組取代」嘅可驗證對照，純 C++17。
#pragma once
#include <cstddef>

namespace hketa { namespace symbols {
struct Entry {
    const char* kotlin_symbol;   // 舊 .kt object 名（已刪，844 呼叫點仍用呢個名）
    const char* cpp_module;      // api/<name>.cpp，編入 libhketa.so
    const char* decision_owner;  // libhketa.so / C++17
    const char* state;           // COMPLETE
};
const Entry* table() noexcept;
std::size_t count() noexcept;
const char* manifestJson() noexcept;
} }
