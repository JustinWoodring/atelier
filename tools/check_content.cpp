#include "content.h"

#include <array>
#include <random>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

int main() {
    const auto tmp =
        fs::temp_directory_path() / ("atelier-content-" + std::to_string(std::random_device{}()) +
                                     "-" + std::to_string(std::random_device{}()));
    if (!fs::create_directory(tmp))
        throw std::runtime_error("Cannot create test fixture directory");
    struct Fixture {
        fs::path root;
        ~Fixture() {
            std::error_code error;
            fs::remove_all(root, error);
        }
        void page(const char* file, const char* title, const char* date) {
            auto path = root / file;
            fs::create_directories(path.parent_path());
            std::ofstream out(path);
            out << "+++\ntitle = \"" << title << "\"\n";
            if (*date)
                out << "date = " << date << '\n';
            out << "+++\n" << file << '\n';
            if (!out)
                throw std::runtime_error("Cannot write " + path.string());
        }
    } fixture{tmp};

    // Deliberately declare fixtures in final shelf order, independent of filename/load order.
    struct Page {
        const char* path;
        const char* id;
        const char* title;
        const char* date;
    };
    const Page pages[] = {
        {"now.md", "now", "Now", ""},
        {"workshop.md", "workshop", "Workshop", "1900-03-01"},
        {"research/recent.md", "research/recent", "Recent", "2024-03-01"},
        {"research/early.md", "research/early", "Early", "2000-02-29"},
        {"blog/rollover/index.md", "blog/rollover", "Rollover", "2024-02-29T23:59:59-00:01"},
        {"blog/z-tie.md", "blog/z-tie", "A title", "2024-03-01 00:00:00.1"},
        {"blog/a-tie.md", "blog/a-tie", "Same title", "'2024-03-01T00:30:00.1000+00:30'"},
        {"blog/b-tie.md", "blog/b-tie", "Same title", "\"2024-03-01T00:00:00.10Z\""},
        {"blog/tiny.md", "blog/tiny", "Tiny", "2024-03-01T00:00:00.0000000000001Z"},
        {"blog/date-only.md", "blog/date-only", "Date only", "2024-03-01 # date at midnight"},
        {"blog/previous.md", "blog/previous", "Previous", "2024-03-01T01:59:59+02:00"},
        {"blog/invalid-zone.md", "blog/invalid-zone", "A", "2025-01-01T00:00:00+00:60"},
        {"blog/invalid-leap-day.md", "blog/invalid-leap-day", "B", "1900-02-29"},
        {"blog/invalid-fraction.md", "blog/invalid-fraction", "C", "2025-01-01T00:00:00.Z"},
        {"blog/invalid-time.md", "blog/invalid-time", "D", "2025-01-01T24:00:00Z"},
        {"blog/undated.md", "blog/undated", "E", ""},
    };
    for (const auto& page : pages)
        fixture.page(page.path, page.title, page.date);

    Content catalog;
    constexpr size_t count = sizeof(pages) / sizeof(pages[0]);
    if (atelierLoadContent(tmp.c_str(), (fixture.root / "honours").c_str(),
                           (fixture.root / "curator.md").c_str(), catalog) != count) {
        std::cerr << "Unexpected catalog size\n";
        return 1;
    }
    for (size_t i = 0; i < count; ++i) {
        const auto& page = pages[i];
        const auto& entry = catalog.entries[i];
        if (entry.file != page.id || entry.title != page.title ||
            entry.body != std::string(page.path) + '\n' ||
            catalog.entryByFile(page.id) != static_cast<int>(i)) {
            std::cerr << "Unexpected catalog entry at " << i << ": expected " << page.id << ", got "
                      << entry.file << '\n';
            return 1;
        }
    }

    fixture.page("case/notice.md", "A direct page", "");
    fixture.page("case/_index.md", "A section index", "");
    fixture.page("case/display/index.md", "A folder page", "");
    fixture.page("case/display.md", "A duplicate ID", "");
    fs::create_directory_symlink(".", fixture.root / "case" / "loop");
    constexpr std::array flat_source{MdSource{"case", "notice", false}};
    std::vector<MdEntry> entries;
    loadMarkdown(fixture.root.string(), flat_source, entries);
    if (entries.size() != 2 || entries[0].file != "case/display" ||
        entries[0].body != "case/display.md\n" || entries[1].file != "case/notice") {
        std::cerr << "A flat source must read its own directory, excluding sections and folders\n";
        return 1;
    }
    constexpr std::array recursive_source{MdSource{"case", "display", true}};
    entries.clear();
    loadMarkdown(fixture.root.string(), recursive_source, entries);
    if (entries.size() != 2 || entries[0].file != "case/display" ||
        entries[0].body != "case/display/index.md\n" ||
        entries[0].dir != (fixture.root / "case/display").string() ||
        entries[1].file != "case/notice") {
        std::cerr << "A recursive source must keep the folder page and skip directory symlinks\n";
        return 1;
    }
}
