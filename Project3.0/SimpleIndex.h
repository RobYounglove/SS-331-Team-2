/**
 * @file SimpleIndex.h
 * @brief Index for the blocked sequence set.
 */
#ifndef SIMPLEINDEX_H
#define SIMPLEINDEX_H

#include "BlockBuffer.h"
#include "HeaderBuffer.h"
#include <iostream>
#include <map>
#include <string>

class SimpleIndex {
public:
    bool build(std::istream& file, HeaderBuffer& header);

    bool read(const std::string& fileName);

    bool write(const std::string& fileName,
               const std::string& dataFile) const;

    bool find(int zipCode, int& rbn) const;

    void dump(std::ostream& out = std::cout) const;

    void clear();

    void insert(int highestKey, int rbn);

    void remove(int highestKey);

    int size() const;

private:
    std::map<int, int> entries;
};

#endif
