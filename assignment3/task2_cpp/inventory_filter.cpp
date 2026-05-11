/*
 * inventory_filter.cpp
 *
 * Reads inventory.json and filters entries based on a command-line criterion:
 *   - "memory"  : prints the entry with the highest RAM
 *   - "cpu"     : prints the entry with the highest CPU speed (GHz)
 *   - "linux"   : prints all Linux entries
 *   - "windows" : prints all Windows entries
 *
 * Build:
 *   g++ -std=c++17 -o inventory_filter inventory_filter.cpp
 *
 * Run:
 *   ./inventory_filter memory
 *   ./inventory_filter cpu
 *   ./inventory_filter linux
 *   ./inventory_filter windows
 */

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Minimal JSON parser for the fixed inventory.json structure
// ---------------------------------------------------------------------------

/**
 * Represents a single host entry from the inventory.
 */
struct HostEntry {
    std::string ip;
    std::string os;
    std::string memory;   // e.g. "4GB"
    std::string cpu;      // e.g. "3.8Ghz"
    std::string disk;

    /** Return numeric memory value in GB for comparison. */
    double memoryGB() const {
        double val = 0.0;
        try {
            std::string num = memory;
            // Strip trailing non-numeric suffix (GB, MB, etc.)
            num.erase(std::remove_if(num.begin(), num.end(),
                                     [](char c) { return std::isalpha(c); }),
                      num.end());
            val = std::stod(num);
            if (memory.find("MB") != std::string::npos ||
                memory.find("mb") != std::string::npos) {
                val /= 1024.0;
            }
        } catch (...) {}
        return val;
    }

    /** Return numeric CPU speed in GHz for comparison. */
    double cpuGHz() const {
        double val = 0.0;
        try {
            std::string num = cpu;
            num.erase(std::remove_if(num.begin(), num.end(),
                                     [](char c) { return std::isalpha(c); }),
                      num.end());
            val = std::stod(num);
        } catch (...) {}
        return val;
    }

    void print() const {
        std::cout << "  IP     : " << ip     << "\n"
                  << "  OS     : " << os     << "\n"
                  << "  Memory : " << memory << "\n"
                  << "  CPU    : " << cpu    << "\n"
                  << "  Disk   : " << disk   << "\n";
    }
};

// ---------------------------------------------------------------------------
// InventoryParser – reads and stores all entries
// ---------------------------------------------------------------------------

class InventoryParser {
public:
    explicit InventoryParser(const std::string& filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file: " + filePath);
        }
        std::ostringstream ss;
        ss << file.rdbuf();
        parse(ss.str());
    }

    const std::vector<HostEntry>& entries() const { return entries_; }

private:
    std::vector<HostEntry> entries_;

    // Extract the value for a given key from a JSON object string.
    std::string extractValue(const std::string& obj, const std::string& key) const {
        std::string search = "\"" + key + "\"";
        auto pos = obj.find(search);
        if (pos == std::string::npos) return "";
        pos = obj.find(':', pos + search.size());
        if (pos == std::string::npos) return "";
        ++pos;
        while (pos < obj.size() && (obj[pos] == ' ' || obj[pos] == '\t')) ++pos;
        if (pos >= obj.size()) return "";

        if (obj[pos] == '"') {
            ++pos;
            auto end = obj.find('"', pos);
            return (end == std::string::npos) ? "" : obj.substr(pos, end - pos);
        }
        // Numeric / boolean value
        auto end = obj.find_first_of(",}\n", pos);
        std::string val = obj.substr(pos, end - pos);
        // trim
        val.erase(val.find_last_not_of(" \t\r\n") + 1);
        return val;
    }

    void parse(const std::string& json) {
        // Locate "inventory" block
        auto invPos = json.find("\"inventory\"");
        if (invPos == std::string::npos)
            throw std::runtime_error("Key 'inventory' not found in JSON.");

        auto blockStart = json.find('{', invPos + 11);
        if (blockStart == std::string::npos)
            throw std::runtime_error("Malformed JSON: no '{' after 'inventory'.");

        // Walk through each IP block
        std::size_t cur = blockStart + 1;
        while (cur < json.size()) {
            // Find next quoted IP key
            auto keyStart = json.find('"', cur);
            if (keyStart == std::string::npos) break;
            auto keyEnd = json.find('"', keyStart + 1);
            if (keyEnd == std::string::npos) break;
            std::string ipKey = json.substr(keyStart + 1, keyEnd - keyStart - 1);

            // Check this looks like an IP (contains '.')
            if (ipKey.find('.') == std::string::npos) {
                cur = keyEnd + 1;
                continue;
            }

            // Find the object block for this IP
            auto objStart = json.find('{', keyEnd + 1);
            if (objStart == std::string::npos) break;
            int depth = 1;
            std::size_t objEnd = objStart + 1;
            while (objEnd < json.size() && depth > 0) {
                if (json[objEnd] == '{') ++depth;
                else if (json[objEnd] == '}') --depth;
                ++objEnd;
            }
            std::string obj = json.substr(objStart, objEnd - objStart);

            HostEntry entry;
            entry.ip     = extractValue(obj, "ip");
            entry.os     = extractValue(obj, "os");
            entry.memory = extractValue(obj, "memory");
            entry.cpu    = extractValue(obj, "cpu");
            entry.disk   = extractValue(obj, "disk");
            entries_.push_back(entry);

            cur = objEnd;
        }
    }
};

// ---------------------------------------------------------------------------
// InventoryFilter – applies filter criteria
// ---------------------------------------------------------------------------

class InventoryFilter {
public:
    explicit InventoryFilter(const std::vector<HostEntry>& entries)
        : entries_(entries) {}

    void apply(const std::string& rawCriteria) const {
        // Normalise to lowercase for case-insensitive matching
        std::string criteria = rawCriteria;
        std::transform(criteria.begin(), criteria.end(), criteria.begin(), ::tolower);

        if (criteria == "memory") {
            filterMaxMemory();
        } else if (criteria == "cpu") {
            filterMaxCPU();
        } else if (criteria == "linux" || criteria == "windows") {
            filterByOS(rawCriteria);
        } else {
            throw std::invalid_argument(
                "Invalid filter criteria: '" + rawCriteria + "'. "
                "Valid options are: memory, cpu, linux, windows.");
        }
    }

private:
    const std::vector<HostEntry>& entries_;

    void filterMaxMemory() const {
        if (entries_.empty()) { std::cout << "No entries found.\n"; return; }
        auto it = std::max_element(entries_.begin(), entries_.end(),
            [](const HostEntry& a, const HostEntry& b) {
                return a.memoryGB() < b.memoryGB();
            });
        std::cout << "Host with maximum memory:\n";
        it->print();
    }

    void filterMaxCPU() const {
        if (entries_.empty()) { std::cout << "No entries found.\n"; return; }
        auto it = std::max_element(entries_.begin(), entries_.end(),
            [](const HostEntry& a, const HostEntry& b) {
                return a.cpuGHz() < b.cpuGHz();
            });
        std::cout << "Host with maximum CPU speed:\n";
        it->print();
    }

    void filterByOS(const std::string& osType) const {
        std::string target = osType;
        // Capitalise first letter to match JSON values like "Linux", "Windows"
        if (!target.empty()) {
            target[0] = static_cast<char>(std::toupper(target[0]));
            std::transform(target.begin() + 1, target.end(), target.begin() + 1, ::tolower);
        }

        std::cout << "Hosts running " << target << ":\n";
        bool found = false;
        for (const auto& e : entries_) {
            if (e.os == target) {
                e.print();
                std::cout << "\n";
                found = true;
            }
        }
        if (!found) {
            std::cout << "  (no matching hosts)\n";
        }
    }
};

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "[Error] Filter criteria argument is required.\n"
                  << "Usage: ./inventory_filter <memory|cpu|linux|windows>\n";
        return 1;
    }

    try {
        InventoryParser parser("inventory.json");
        InventoryFilter filter(parser.entries());
        filter.apply(argv[1]);
    } catch (const std::invalid_argument& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    } catch (const std::runtime_error& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 2;
    }

    return 0;
}
