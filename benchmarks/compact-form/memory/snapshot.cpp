#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include <stdexcept>

struct Counts {
    uint64_t commit{}, residentPrivate{}, residentShared{};
};

static std::wstring label(HANDLE process, const MEMORY_BASIC_INFORMATION& region) {
    if (region.Type == MEM_PRIVATE) return L"MEM_PRIVATE";
    wchar_t name[2048]{};
    DWORD length = GetMappedFileNameW(process, region.BaseAddress, name, 2048);
    std::wstring key(name, length);
    auto split = key.find_last_of(L"\\/");
    if (split != key.npos) key.erase(0, split + 1);
    return (region.Type == MEM_IMAGE ? L"IMAGE:" : L"MAPPED:") + (key.empty() ? L"<unnamed>" : key);
}

static void countPages(HANDLE process, const MEMORY_BASIC_INFORMATION& region, DWORD pageSize, Counts& total) {
    total.commit += region.RegionSize;
    auto begin = reinterpret_cast<uintptr_t>(region.BaseAddress);
    auto end = begin + region.RegionSize;
    std::vector<PSAPI_WORKING_SET_EX_INFORMATION> pages;
    pages.reserve(2048);
    while (begin < end) {
        pages.clear();
        while (begin < end && pages.size() < pages.capacity()) {
            PSAPI_WORKING_SET_EX_INFORMATION page{};
            page.VirtualAddress = reinterpret_cast<void*>(begin);
            pages.push_back(page);
            begin += pageSize;
        }
        if (!QueryWorkingSetEx(process, pages.data(), static_cast<DWORD>(pages.size() * sizeof(pages[0]))))
            throw std::runtime_error("QueryWorkingSetEx failed");
        for (const auto& page : pages) {
            if (!page.VirtualAttributes.Valid) continue;
            auto& counter = page.VirtualAttributes.Shared ? total.residentShared : total.residentPrivate;
            counter += pageSize;
        }
    }
}

static void snapshot(HANDLE process) {
    PROCESS_MEMORY_COUNTERS_EX memory{};
    if (!GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)))
        throw std::runtime_error("GetProcessMemoryInfo failed");
    std::printf("PRIVATE_BYTES,%llu,0,0\n", static_cast<unsigned long long>(memory.PrivateUsage));
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    std::map<std::wstring, Counts> totals;
    uintptr_t addr = 0;
    MEMORY_BASIC_INFORMATION region{};
    while (VirtualQueryEx(process, reinterpret_cast<void*>(addr), &region, sizeof(region))) {
        if (region.State == MEM_COMMIT)
            countPages(process, region, info.dwPageSize, totals[label(process, region)]);
        auto next = reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize;
        if (next <= addr) break;
        addr = next;
    }
    for (const auto& [key, stats] : totals)
        std::printf("%ls,%llu,%llu,%llu\n", key.c_str(), (unsigned long long)stats.commit,
                    (unsigned long long)stats.residentPrivate, (unsigned long long)stats.residentShared);
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE,
                                 std::strtoul(argv[1], nullptr, 10));
    if (!process) return 1;
    int result = 0;
    try { snapshot(process); }
    catch (const std::exception& error) { std::fprintf(stderr, "%s\n", error.what()); result = 1; }
    CloseHandle(process);
    return result;
}
