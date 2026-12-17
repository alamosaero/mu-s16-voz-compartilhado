#pragma once

#include <mutex>

namespace LocalGlow {
struct Entry {
    unsigned item, visual, server, serial, shop;
};

class Models {
public:
    Models() {
        std::ifstream file("glow-models.txt");
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream fields(line);
            Entry row{};
            std::string extra;
            if (!(fields >> row.item >> row.visual >> row.server >> row.serial >> row.shop)
                || (fields >> extra) || !Valid(row) || Conflict(row)) continue;
            used.push_back(row);
        }

        std::ifstream poolFile("glow-pool.txt");
        while (std::getline(poolFile, line)) {
            std::istringstream fields(line);
            Entry row{};
            std::string extra;
            if (!(fields >> row.item >> row.visual) || (fields >> extra) || !Valid(row)) continue;
            const auto duplicate = [&](const Entry& other) { return other.visual == row.visual; };
            if (std::none_of(pool.begin(), pool.end(), duplicate))
                pool.push_back(row);
        }
    }

    unsigned Resolve(Entry key, bool reserve) {
        std::lock_guard<std::mutex> lock(mutex);

        if (!key.serial && !key.shop) return key.item;
        for (const auto& row : used) {
            if (SameSerial(row, key)) return row.item == key.item ? row.visual : key.item;
        }
        if (!reserve) return key.item;

        for (const auto& candidate : pool) {
            if (candidate.item != key.item) continue;
            key.visual = candidate.visual;
            if (Conflict(key)) continue;
            if (!Persist(key)) return key.item;
            used.push_back(key);
            return key.visual;
        }
        return key.item;
    }

private:
    static bool Valid(const Entry& row) {
        return row.item != row.visual && row.visual < 12 * 512 &&
            row.item / 512 == row.visual / 512;
    }
    static bool SameSerial(const Entry& a, const Entry& b) {
        return a.server == b.server && a.serial == b.serial && a.shop == b.shop;
    }
    bool Conflict(const Entry& key) const {
        return std::any_of(used.begin(), used.end(), [&](const Entry& row) {
            return row.visual == key.visual || row.item == key.visual ||
                row.visual == key.item || SameSerial(row, key);
        });
    }
    bool Persist(const Entry& selected) {
        const auto writeRow = [](std::ostream& out, const Entry& row) {
            out << row.item << ' ' << row.visual << ' ' << row.server << ' ' << row.serial << ' ' << row.shop << '\n';
        };
        std::ofstream out("glow-models.tmp", std::ios::binary | std::ios::trunc);
        for (const auto& row : used) writeRow(out, row);
        writeRow(out, selected);
        out.close();
        return out && MoveFileExA("glow-models.tmp", "glow-models.txt",
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    }

    std::mutex mutex;
    std::vector<Entry> used;
    std::vector<Entry> pool;
};

inline unsigned VisualId(Entry key, bool reserve = false)
{
    static Models models;
    return models.Resolve(key, reserve);
}
inline unsigned VisualId(const Item& item, bool reserve = false)
{
    return VisualId(Entry{item.GetItem(),0,item.GetSerialServer(),item.GetSerial(),item.GetSerialShop()}, reserve);
}

inline void WritePalette(const std::vector<Entry>& active, const char* name)
{
    std::ostringstream colors;
    if (!active.empty()) {
        std::ostringstream ids;
        for (const auto& item : active) {
            if (ids.tellp() > 0) ids << ',';
            ids << '(' << item.server << ',' << item.serial << ',' << item.shop << ')';
        }
        auto result = MuDatabase.PQuery(
            "SELECT serial_server, serial_number, serial_cash_shop, red, green, blue "
            "FROM item_glow_rgb WHERE (serial_server, serial_number, serial_cash_shop) IN (%s)",ids.str().c_str());
        if (result) {
            do {
                Field* row=result->Fetch();
                for (const auto& item : active) {
                    if (item.server != row[0].GetUInt16() || item.serial != row[1].GetUInt32() ||
                        item.shop != row[2].GetUInt32()) continue;
                    colors << item.visual << ' ' << unsigned(row[3].GetUInt8()) << ' '
                           << unsigned(row[4].GetUInt8()) << ' ' << unsigned(row[5].GetUInt8()) << '\n';
                    break;
                }
            } while (result->NextRow());
        }
    }
    const auto path=std::string("../../MU VoZ SS16.1/Data/Interface/GFx/GlowRGB/")+name;
    const auto tmp=path+".tmp";
    std::ofstream out(tmp, std::ios::binary|std::ios::trunc);
    out << colors.str();
    out.close();
    if (out) MoveFileExA(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING);
}
}
