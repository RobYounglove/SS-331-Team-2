/**
 * @file SSDump.cpp
 * @brief Displays physical, logical and index dumps.
 */
#include "SimpleIndex.h"
#include "BlockBuffer.h"
#include "HeaderBuffer.h"
#include <fstream>
#include <iostream>
#include <set>
#include <string>

using namespace std;

void printHeads(HeaderBuffer& header) {
    cout << "List Head: " << header.listHead << endl;
    cout << "Avail Head: " << header.availHead << endl;
}

void printBlock(BlockBuffer& block) {
    if (block.isAvail()) {
        cout << "AVAIL -> " << block.getNext() << endl;
        return;
    }

    cout << block.getPrev() << "  ";

    for (int key : block.getKeys()) {
        cout << padNumber(key, 5) << " ";
    }

    cout << " " << block.getNext() << endl;
}

bool physicalDump(istream& file, HeaderBuffer& header) {
    cout << "\nPhysical Dump" << endl;
    printHeads(header);

    BlockBuffer block(header.blockSize);

    for (int rbn = 0; rbn < header.blockCount; rbn++) {
        if (!block.read(file, rbn, header)) {
            return false;
        }

        cout << "Block " << rbn << ": ";
        printBlock(block);
    }

    return true;
}

bool logicalDump(istream& file, HeaderBuffer& header) {
    cout << "\nLogical Dump" << endl;
    printHeads(header);

    BlockBuffer block(header.blockSize);
    set<int> visited;
    int rbn = header.listHead;

    while (rbn != -1) {
        if (!visited.insert(rbn).second) {
            cerr << "Error: circular block link" << endl;
            return false;
        }

        if (!block.read(file, rbn, header) || block.isAvail()) {
            cerr << "Error: invalid active block" << endl;
            return false;
        }

        cout << "Block " << rbn << ": ";
        printBlock(block);

        rbn = block.getNext();
    }

    return true;
}

int main(int argc, char* argv[]) {
    string dataFile = "us_postal_codes.ss.txt";

    bool physical = false;
    bool logical = false;
    bool indexDump = false;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-d" && i + 1 < argc) {
            dataFile = argv[++i];
        }
        else if (arg == "-physical") {
            physical = true;
        }
        else if (arg == "-logical") {
            logical = true;
        }
        else if (arg == "-index") {
            indexDump = true;
        }
        else {
            cerr << "Error: invalid argument " << arg << endl;
            return 1;
        }
    }

    if (!physical && !logical && !indexDump) {
        physical = logical = indexDump = true;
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

    if (physical && !physicalDump(file, header)) {
        return 1;
    }

    if (logical && !logicalDump(file, header)) {
        return 1;
    }

    if (indexDump) {
        SimpleIndex index;

        if (!index.read(header.indexFileName)) {
            cerr << "Error: cannot read index file" << endl;
            return 1;
        }

        cout << "\nIndex Dump" << endl;
        index.dump();
    }

    return 0;
}
