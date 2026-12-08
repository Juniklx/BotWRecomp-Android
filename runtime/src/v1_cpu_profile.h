// Optional Linux/Android CPU profiler. Sample procfs only on the existing stats report.
#pragma once
#if defined(__linux__) || defined(__ANDROID__)
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <unistd.h>
#include "log.h"
namespace v1profile {
struct ThreadSample {
    unsigned long long ticks = 0, start = 0;
    int cpu = -1;
    std::string name;
};
inline void report() {
    static const bool enabled = [] { const char* e = std::getenv("BOTW_PROFILE"); return e && std::strcmp(e, "1") == 0; }();
    if (!enabled) return;
    using Clock = std::chrono::steady_clock;
    static std::unordered_map<long, ThreadSample> prev;
    static auto last = Clock::now();
    const auto now = Clock::now();
    const double seconds = std::chrono::duration<double>(now - last).count();
    const long hz = sysconf(_SC_CLK_TCK);
    if (hz <= 0) return;
    DIR* dir = opendir("/proc/self/task");
    if (!dir) { LOG("[V1-CPU] /proc/self/task unavailable"); return; }
    std::unordered_map<long, ThreadSample> cur;
    struct Row { long tid; double pct; ThreadSample sample; };
    std::vector<Row> rows;
    double total = 0;
    while (auto* ent = readdir(dir)) {
        char* end = nullptr;
        const long tid = std::strtol(ent->d_name, &end, 10);
        if (tid <= 0 || !end || *end) continue;
        std::ifstream file(std::string("/proc/self/task/") + ent->d_name + "/stat");
        std::string line;
        if (!std::getline(file, line)) continue;
        const auto l = line.find('('), r = line.rfind(')');
        if (l == std::string::npos || r == std::string::npos || r <= l) continue;
        std::istringstream in(line.substr(r + 1));
        std::vector<std::string> f;
        for (std::string s; in >> s;) f.push_back(s);
        if (f.size() < 37) continue;
        ThreadSample t;
        t.name = line.substr(l + 1, r - l - 1);
        t.ticks = std::strtoull(f[11].c_str(), nullptr, 10) + std::strtoull(f[12].c_str(), nullptr, 10);
        t.start = std::strtoull(f[19].c_str(), nullptr, 10);
        t.cpu = std::atoi(f[36].c_str());
        const auto it = prev.find(tid);
        if (seconds > 0 && it != prev.end() && it->second.start == t.start && t.ticks >= it->second.ticks) {
            const double pct = 100.0 * (t.ticks - it->second.ticks) / hz / seconds;
            total += pct;
            rows.push_back({tid, pct, t});
        }
        cur.emplace(tid, std::move(t));
    }
    closedir(dir);
    prev.swap(cur);
    last = now;
    if (rows.empty()) return;
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.pct > b.pct; });
    LOG("[V1-CPU] interval_s=%.3f sampled_threads=%zu matched_threads=%zu cpu_pct_sum=%.1f (100=one core)", seconds, prev.size(), rows.size(), total);
    for (size_t i = 0; i < std::min<size_t>(rows.size(), 10); ++i) {
        const auto& row = rows[i];
        LOG("[V1-CPU] tid=%ld name=%s cpu_pct=%.1f last_cpu=%d", row.tid, row.sample.name.c_str(), row.pct, row.sample.cpu);
    }
}
}
#else
namespace v1profile { inline void report() {} }
#endif
