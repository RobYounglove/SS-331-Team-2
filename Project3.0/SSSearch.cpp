/**
 * @file SSSearch.cpp
 * @brief Searches ZIP codes in a blocked sequence set.
 */
#include "SimpleIndex.h"
#include "BlockBuffer.h"
#include "HeaderBuffer.h"
#include "ZipCodeRecord.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    string dataFile = "us_postal_codes.ss.txt";
    vector<int> zipCodes;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-d" && i + 1 < argc) {
            dataFile = argv[++i];
        }
        else if (arg.substr(0, 2) == "-Z") {
            string zip = arg.substr(2);

            if (zip.empty() || zip.size() > 5 ||
                zip.find_first_not_of("0123456789") != string::npos) {
                cerr << "Error: invalid ZIP code " << zip << endl;
                return 1;
            }

            zipCodes.push_back(stoi(zip));
        }
        else {
            cerr << "Error: invalid argument " << arg << endl;
            return 1;
        }
    }

    if (zipCodes.empty()) {
        cout << "Usage: SSSearch -d file -Z56301 -Z56302" << endl;
        return 1;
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

    SimpleIndex index;

    if (!index.read(header.indexFileName)) {
        cerr << "Error: cannot read index file" << endl;
        return 1;
    }

    BlockBuffer block(header.blockSize);

    for (int zip : zipCodes) {
        int rbn;
        bool found = false;

        cout << "\nSearching ZIP code: "
             << padNumber(zip, 5) << endl;

        if (index.find(zip, rbn)) {
            if (!block.read(file, rbn, header)) {
                cerr << "Error: cannot read block" << endl;
                return 1;
            }

            vector<ZipCodeRecord> records;

            if (!block.unpack(records)) {
                cerr << "Error: cannot unpack block" << endl;
                return 1;
            }

            for (auto& record : records) {
                if (record.zipCode == zip) {
                    cout << "Found in block: " << rbn << endl;
                    cout << "ZIP Code: "
                         << padNumber(record.zipCode, 5) << endl;
                    cout << "Place: " << record.placeName << endl;
                    cout << "State: " << record.state << endl;
                    cout << "County: " << record.county << endl;
                    cout << "Latitude: " << record.latitude << endl;
                    cout << "Longitude: " << record.longitude << endl;

                    found = true;
                    break;
                }
            }
        }

        if (!found) {
            cout << "ZIP code not found." << endl;
        }
    }

    return 0;
}
