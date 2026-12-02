/**
 * @file SimpleIndex.cpp
 * @brief Implements the sequence set index.
 */
#include "SimpleIndex.h"
#include <fstream>
#include <set>
#include <sstream>

bool SimpleIndex::build(std::istream& file, HeaderBuffer& header) {
    clear();

    BlockBuffer block(header.blockSize);
    std::set<int> visited;
    int rbn = header.listHead;

    while (rbn != -1) {
        if (!visited.insert(rbn).second ||
            !block.read(file, rbn, header) ||
            block.isAvail()) {
            clear();
            return false;
        }

        int key = block.getHighestKey();

        if (key < 0 || entries.count(key)) {
            clear();
            return false;
        }

        entries[key] = rbn;
        rbn = block.getNext();
    }

    return true;
}

bool SimpleIndex::read(const std::string& fileName) {
    clear();

    std::ifstream file(fileName);
    if (!file.is_open()) {
        return false;
    }

    std::string line;

    if (!std::getline(file, line) ||
        line.find("SimpleIndex DataFile=") != 0) {
        return false;
    }

    auto pos = line.rfind(" Entries=");
    if (pos == std::string::npos) {
        return false;
    }

    int expected;
    std::istringstream countStream(line.substr(pos + 9));

    if (!(countStream >> expected) || expected < 0) {
        return false;
    }

    int key, rbn;
    std::set<int> usedBlocks;

    while (std::getline(file, line)) {
        std::istringstream row(line);
        std::string extra;

        if (!(row >> key >> rbn) ||
            (row >> extra) ||
            key < 0 || key > 99999 || rbn < 0 ||
            entries.count(key) ||
            !usedBlocks.insert(rbn).second) {
            clear();
            return false;
        }

        entries[key] = rbn;
    }

    if (file.bad() || size() != expected) {
        clear();
        return false;
    }

    return true;
}

bool SimpleIndex::write(const std::string& fileName,
                        const std::string& dataFile) const {
    std::ofstream file(fileName, std::ios::binary);

    if (!file.is_open()) {
        return false;
    }

    file << "SimpleIndex DataFile=" << dataFile
         << " Entries=" << padNumber(size(), 5) << "\n";

    for (const auto& entry : entries) {
        file << padNumber(entry.first, 5) << " "
             << padNumber(entry.second, 5) << "\n";
    }

    file.close();
    return !file.fail();
}

bool SimpleIndex::find(int zipCode, int& rbn) const {
    auto it = entries.lower_bound(zipCode);

    if (it == entries.end()) {
        return false;
    }

    rbn = it->second;
    return true;
}

void SimpleIndex::dump(std::ostream& out) const {
    out << "Simple Index" << "\n";
    out << "Highest Key   RBN" << "\n";

    for (const auto& entry : entries) {
        out << padNumber(entry.first, 5) << "         "
            << padNumber(entry.second, 5) << "\n";
    }
}

void SimpleIndex::clear() {
    entries.clear();
}

void SimpleIndex::insert(int highestKey, int rbn) {
    entries[highestKey] = rbn;
}

void SimpleIndex::remove(int highestKey) {
    entries.erase(highestKey);
}

int SimpleIndex::size() const {
    return static_cast<int>(entries.size());
}
