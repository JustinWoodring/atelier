// atelier/content.h — what the house reads: the keeper's journals (the site's markdown), the Salon's
// facts (honours/*.md) and the Curator's brief (curator.md).
#pragma once
#include <dessendre/dessendre.h>
#include <string>
#include <vector>

// a keeper's page: the engine's markdown entry (file, slug, title, kind, date, description, dir, body)
using JournalEntry = MdEntry;
struct Honour {
    std::string id, kind /* degree | charter | publication | poster | cv */, title, institution, field, detail, years,
        seal /* gold | crimson | none */, plate, plateSub, authors, venue, link, body;
};
struct Content {
    std::vector<JournalEntry> entries;
    std::vector<Honour> honours;
    std::string curatorPrompt;
    int entryByFile(const std::string& f) const { for (size_t i = 0; i < entries.size(); i++) if (entries[i].file == f) return (int)i; return -1; }
    int honourById(const std::string& id) const { for (size_t i = 0; i < honours.size(); i++) if (honours[i].id == id) return (int)i; return -1; }
};
// journalsDir holds blog/, research/ and the top-level pages; honoursDir holds one record per Salon object.
int atelierLoadContent(const char* journalsDir, const char* honoursDir, const char* curatorFile, Content& out);
