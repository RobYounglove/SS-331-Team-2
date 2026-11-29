/** @file SSCreate.cpp
 * @brief Makes the blocked sequence set file and the simple index file.
 *
 * Usage: SSCreate -i input.li.txt -o output.ss.txt -x index.idx.txt -b blockSize -m minPercent
 */
#include "BlockBuffer.h"
#include "HeaderBuffer.h"
#include "LengthIndicatedBuffer.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using namespace std;

/** @brief Prints how to use the program. */
void printUsage(){
    cout << "Usage: SSCreate -i input.li.txt -o output.ss.txt -x index.idx.txt -b blockSize -m minPercent" << endl;
    cout << "  -i  length indicated file to read (default us_postal_codes.li.txt)" << endl;
    cout << "  -o  sequence set file to make (default us_postal_codes.ss.txt)" << endl;
    cout << "  -x  index file to make (default us_postal_codes.idx.txt)" << endl;
    cout << "  -b  block size (default 512)" << endl;
    cout << "  -m  minimum block capacity percent (default 50)" << endl;
}

/** @brief Reads the length indicated file and makes the sequence set and index. */
int main(int argc, char* argv[]){
    // defaults
    string inputName = "us_postal_codes.li.txt";
    string outputName = "us_postal_codes.ss.txt";
    string indexName = "us_postal_codes.idx.txt";
    int blockSize = 512;
    int minPercent = 50;

    // command line options
    for(int i = 1; i < argc; i++){
        string arg = argv[i];
        if(arg == "-i" && i + 1 < argc){
            i++;
            inputName = argv[i];
        }
        else if(arg == "-o" && i + 1 < argc){
            i++;
            outputName = argv[i];
        }
        else if(arg == "-x" && i + 1 < argc){
            i++;
            indexName = argv[i];
        }
        else if(arg == "-b" && i + 1 < argc){
            i++;
            blockSize = atoi(argv[i]);
        }
        else if(arg == "-m" && i + 1 < argc){
            i++;
            minPercent = atoi(argv[i]);
        }
        else{
            cout << "Error: bad option " << arg << endl;
            printUsage();
            return 1;
        }
    }

    if(blockSize <= 15 || blockSize > 99999){
        cout << "Error: block size has to be between 16 and 99999" << endl;
        return 1;
    }
    if(minPercent < 1 || minPercent > 100){
        cout << "Error: minimum capacity has to be 1 to 100" << endl;
        return 1;
    }

    // read the length indicated file
    ifstream input(inputName, ios::binary);
    if(!input.is_open()){
        cout << "Error: could not open " << inputName << endl;
        return 1;
    }

    HeaderBuffer inputHeader;
    if(!inputHeader.read(input)){
        return 1;
    }

    // a map sorts them by zip code for us, and won't take the same zip twice
    map<int, LengthIndicatedBuffer> records;
    LengthIndicatedBuffer record;
    while(record.read(input)){
        int zip = record.getZipCode();
        if(zip < 0){
            cout << "Skipping record with a bad zip code: " << record.getRecord() << endl;
        }
        else if(records.count(zip) > 0){
            cout << "Skipping duplicate zip code " << padNumber(zip, 5) << endl;
        }
        else{
            records[zip] = record;
        }
    }
    input.close();

    // set up the header for the new file
    HeaderBuffer header;
    header.fileStructureType = "BlockedSequenceSet,CommaSeparatedFields,LengthIndicatedRecords";
    header.blockSize = blockSize;
    header.minBlockCapacity = minPercent;
    header.indexFileName = indexName;
    header.fields = inputHeader.fields;
    header.stale = true; // set back to false at the end when everything is written

    ofstream output(outputName, ios::binary);
    if(!output.is_open()){
        cout << "Error: could not create " << outputName << endl;
        return 1;
    }
    header.write(output);

    // fill up the blocks
    vector<int> indexKeys; // highest key in each block
    vector<int> indexRBNs; // RBN of that block
    BlockBuffer block(blockSize);
    int rbn = 0;

    for(map<int, LengthIndicatedBuffer>::iterator it = records.begin(); it != records.end(); it++){
        LengthIndicatedBuffer current = it->second;

        if(current.getPackedSize() > block.usableBytes()){
            cout << "Error: record is too big for a block (" << current.getPackedSize()
                 << " bytes, block holds " << block.usableBytes() << "): "
                 << current.getRecord() << endl;
            return 1;
        }

        // block is full, so write it and start the next one
        if(!block.fits(current)){
            block.setNext(rbn + 1);
            block.write(output, rbn, header);
            indexKeys.push_back(block.getHighestKey());
            indexRBNs.push_back(rbn);

            rbn++;
            block.clear();
            block.setPrev(rbn - 1);
        }

        block.addRecord(current);
        header.recordCount++;
    }

    // write the last block
    if(block.getCount() > 0){
        block.setNext(-1);
        block.write(output, rbn, header);
        indexKeys.push_back(block.getHighestKey());
        indexRBNs.push_back(rbn);
        header.blockCount = rbn + 1;
        header.listHead = 0;
    }

    // write the index file
    ofstream indexFile(indexName, ios::binary);
    if(!indexFile.is_open()){
        cout << "Error: could not create " << indexName << endl;
        return 1;
    }
    indexFile << "SimpleIndex DataFile=" << outputName << " Entries=" << padNumber(indexKeys.size(), 5) << "\n";
    for(int i = 0; i < indexKeys.size(); i++){
        indexFile << padNumber(indexKeys[i], 5) << " " << padNumber(indexRBNs[i], 5) << "\n";
    }
    indexFile.close();

    // done, rewrite the header with the counts and stale = 0
    header.stale = false;
    output.seekp(0);
    header.write(output);
    output.close();

    cout << "Created " << outputName << endl;
    cout << "  records: " << header.recordCount << endl;
    cout << "  blocks: " << header.blockCount << endl;
    cout << "  block size: " << blockSize << " (" << block.usableBytes() << " usable)" << endl;
    cout << "  min capacity: " << minPercent << "%" << endl;
    cout << "Created " << indexName << " with " << indexKeys.size() << " entries" << endl;
    return 0;
}
