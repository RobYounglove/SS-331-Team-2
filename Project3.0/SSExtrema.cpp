/**
 * @file SSExtrema.cpp
 * @brief Calculates geographic extrema from a blocked sequence set.
 */
#include "BlockBuffer.h"
#include "HeaderBuffer.h"
#include "ZipCodeBuffer.h"
#include "ZipCodeRecord.h"
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    string dataFile = "us_postal_codes.ss.txt";

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-d" && i + 1 < argc) {
            dataFile = argv[++i];
        }
        else {
            cerr << "Usage: SSExtrema -d file" << endl;
            return 1;
        }
    }

    ifstream file(dataFile, ios::binary);

    if (!file.is_open()) {
        cerr << "Error: cannot open " << dataFile << endl;
        return 1;
    }

    HeaderBuffer header;

    if (!header.read(file) || !header.isBlocked()) {
        cerr << "Error: invalid sequence set file" << endl;
        return 1;
    }

    if (header.stale) {
        cerr << "Error: sequence set is marked stale" << endl;
        return 1;
    }

    Buffer buffer;
    BlockBuffer block(header.blockSize);

    set<int> visited;
    int rbn = header.listHead;
    int processed = 0;

    while (rbn != -1) {
        if (!visited.insert(rbn).second) {
            cerr << "Error: circular block link" << endl;
            return 1;
        }

        if (!block.read(file, rbn, header) || block.isAvail()) {
            cerr << "Error: invalid active block" << endl;
            return 1;
        }

        vector<ZipCodeRecord> records;

        if (!block.unpack(records)) {
            cerr << "Error: cannot unpack block" << endl;
            return 1;
        }

        for (const auto& record : records) {
            buffer.setZipCode(record.zipCode);
            buffer.setPlaceName(record.placeName);
            buffer.setState(record.state);
            buffer.setLatitude(record.latitude);
            buffer.setLongitude(record.longitude);

            buffer.findExtrema();
            processed++;
        }

        rbn = block.getNext();
    }

    if (processed != header.recordCount) {
        cerr << "Error: record count mismatch" << endl;
        return 1;
    }

    cout << "File: " << dataFile << endl;
    cout << "Processed records: " << processed << endl;
    cout << "\nZIP Code Results\n";
    cout << "-----------------------------\n";

    buffer.displayTable();

    return 0;
}
