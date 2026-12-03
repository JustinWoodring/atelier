// atelier/content.cpp
#include "content.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

struct EntryTime {
    std::int64_t seconds;
    std::string_view fraction;
};

static bool digit(char c){ return c >= '0' && c <= '9'; }

static std::optional<EntryTime> entryTime(std::string_view s){
    using namespace std::chrono;
    if (!s.empty() && s.back() == '\r') s.remove_suffix(1);
    auto number = [&](size_t start, size_t count){
        int n = 0;
        for (char c : s.substr(start, count)){
            if (!digit(c)) return -1;
            n = n * 10 + c - '0';
        }
        return n;
    };
    if (s.size() < 10 || s[4] != '-' || s[7] != '-') return {};
    const int y = number(0, 4);
    const auto date = year{y}/number(5, 2)/number(8, 2);
    if (y < 0 || !date.ok()) return {};
    EntryTime result{sys_days{date}.time_since_epoch().count() * std::int64_t{86400}, {}};
    // Dates start at midnight; zone-less datetimes use the same UTC calendar.
    if (s.size() == 10) return result;
    if (s.size() < 19 || (s[10] != 'T' && s[10] != 't' && s[10] != ' ') || s[13] != ':' || s[16] != ':') return {};
    const int h = number(11, 2), m = number(14, 2), sec = number(17, 2);
    if (h < 0 || h > 23 || m < 0 || m > 59 || sec < 0 || sec > 59) return {};
    result.seconds += h * 3600 + m * 60 + sec;
    size_t p = 19;
    if (p < s.size() && s[p] == '.'){
        const size_t start = ++p;
        while (p < s.size() && digit(s[p])) ++p;
        if (p == start) return {};
        // Strip trailing zeros so equal instants tie and lexical digit order preserves arbitrary precision.
        size_t end = p;
        while (end > start && s[end - 1] == '0') --end;
        result.fraction = s.substr(start, end - start);
    }
    if (p == s.size() || (p + 1 == s.size() && (s[p] == 'Z' || s[p] == 'z'))) return result;
    if (s.size() - p != 6 || (s[p] != '+' && s[p] != '-') || s[p + 3] != ':') return {};
    const int oh = number(p + 1, 2), om = number(p + 4, 2);
    if (oh < 0 || oh > 23 || om < 0 || om > 59) return {};
    result.seconds += (s[p] == '+' ? -1 : 1) * (oh * 3600 + om * 60);
    return result;
}

static std::string field(const std::map<std::string, std::string>& m, const char* k, std::string d = ""){ auto it = m.find(k); return it == m.end() ? d : it->second; }

int atelierLoadContent(const char* journalsDir, const char* honoursDir, const char* curatorFile, Content& out){
    out.entries.clear(); out.honours.clear(); out.curatorPrompt.clear();
    const MdSource sources[3] = { {"blog", "essay", true}, {"research", "research", true}, {"", "journal", false} };
    loadMarkdown(journalsDir, sources, 3, out.entries);
    // Decorate once: parse timestamps before sorting, then move entries in-place.
    struct ShelfKey {
        size_t index;
        int rank;
        std::optional<EntryTime> time;
    };
    std::vector<ShelfKey> order;
    order.reserve(out.entries.size());
    for (const auto& e : out.entries){
        const int rank = e.kind == "journal" ? (e.file == "now" ? 0 : 1) : e.kind == "research" ? 2 : 3;
        order.push_back({order.size(), rank, entryTime(e.date)});
    }
    std::sort(order.begin(), order.end(), [&](const ShelfKey& a, const ShelfKey& b){
        if (a.rank != b.rank) return a.rank < b.rank;
        if (a.time.has_value() != b.time.has_value()) return a.time.has_value();
        if (a.time){
            if (a.time->seconds != b.time->seconds) return a.time->seconds > b.time->seconds;
            if (a.time->fraction != b.time->fraction) return a.time->fraction > b.time->fraction;
        }
        const auto& lhs = out.entries[a.index];
        const auto& rhs = out.entries[b.index];
        if (lhs.title != rhs.title) return lhs.title < rhs.title;
        return lhs.file < rhs.file;
    });
    for (size_t i = 0; i < order.size(); ++i){
        if (order[i].index == i) continue;
        auto entry = std::move(out.entries[i]);
        size_t dest = i;
        while (order[dest].index != i){
            const size_t src = order[dest].index;
            out.entries[dest] = std::move(out.entries[src]);
            order[dest].index = dest;
            dest = src;
        }
        out.entries[dest] = std::move(entry);
        order[dest].index = dest;
    }
    std::vector<MdRecord> recs;
    loadRecords(honoursDir, recs);
    for (auto& r : recs){
        Honour h; h.id = r.id; h.body = r.body;
        h.kind = field(r.meta, "kind", "degree"); h.title = field(r.meta, "title", r.id);
        h.institution = field(r.meta, "institution"); h.field = field(r.meta, "field"); h.detail = field(r.meta, "detail");
        h.years = field(r.meta, "years"); h.seal = field(r.meta, "seal", "gold"); h.plate = field(r.meta, "plate", h.title);
        h.plateSub = field(r.meta, "plate_sub"); h.authors = field(r.meta, "authors"); h.venue = field(r.meta, "venue"); h.link = field(r.meta, "link");
        out.honours.push_back(h);
    }
    out.curatorPrompt = readFileStr(curatorFile);
    return (int)out.entries.size();
}
