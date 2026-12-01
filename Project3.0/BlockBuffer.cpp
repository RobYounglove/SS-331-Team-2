/** @file BlockBuffer.cpp
 * @brief Implements the block buffer.
 */
#include "BlockBuffer.h"
#include <algorithm>
#include <cstdlib>

BlockBuffer::BlockBuffer(int size){
    blockSize = size;
    clear();
}

void BlockBuffer::clear(){
    count = 0;
    prev = -1;
    next = -1;
    records = "";
}

bool BlockBuffer::read(istream& file, int rbn, HeaderBuffer& header){
    if(rbn < 0 || rbn >= header.blockCount){
        cout << "Error: block " << rbn << " is not in the file" << endl;
        return false;
    }

    blockSize = header.blockSize;
    string data(blockSize, ' ');

    file.clear();
    // Calculate the physical byte offset of the requested block.
    file.seekg(header.headerSize + rbn * blockSize);
    if(!file.read(&data[0], blockSize)){
        cout << "Error: couldn't read block " << rbn << endl;
        return false;
    }

    clear();
    count = atoi(data.substr(0, 4).c_str());

    // avail block only has the next avail RBN
    if(count == 0){
        next = atoi(data.substr(4, 5).c_str());
        return true;
    }

    prev = atoi(data.substr(4, 5).c_str());
    next = atoi(data.substr(9, 5).c_str());

    // records start at byte 14, go through them to find where they end
    string rest = data.substr(14, blockSize - 15);
    int pos = 0;
    LengthIndicatedBuffer record;
    for(int i = 0; i < count; i++){
        if(!record.readFromBlock(rest, pos)){
            cout << "Error: block " << rbn << " is supposed to have " << count
                 << " records but only has " << i << endl;
            return false;
        }
    }
    records = rest.substr(0, pos);

    return true;
}

bool BlockBuffer::write(ostream& file, int rbn, HeaderBuffer& header){
    string data;

    if(count == 0){
        data = "0000" + padNumber(next, 5);
    }
    else{
        data = padNumber(count, 4) + padNumber(prev, 5) + padNumber(next, 5) + records;
    }

    // fill the rest with spaces and put a newline at the end
    // so each block shows up as one line in notepad
    while(data.length() < blockSize - 1){
        data += ' ';
    }
    data += '\n';

    // Position the output stream at the target block.
    file.seekp(header.headerSize + rbn * blockSize);
    file.write(data.c_str(), blockSize);
    return !file.fail();
}

bool BlockBuffer::fits(LengthIndicatedBuffer& record){
    return usedBytes() + record.getPackedSize() <= usableBytes();
}

bool BlockBuffer::addRecord(LengthIndicatedBuffer& record){
    if(!fits(record)){
        return false;
    }
    // Append the serialized record and update the record count.
    records += record.getPacked();
    count++;
    return true;
}

bool BlockBuffer::unpack(vector<ZipCodeRecord>& recordList){
    recordList.clear();
    int pos = 0;
    LengthIndicatedBuffer record;

    while(record.readFromBlock(records, pos)){
        ZipCodeRecord zip;
        if(!record.unpack(zip)){
            cout << "Error: bad record in block: " << record.getRecord() << endl;
            return false;
        }
        recordList.push_back(zip);
    }

    // should already be sorted but just in case
    // Maintain ascending ZIP code order.
    sort(recordList.begin(), recordList.end());

    return recordList.size() == count;
}

bool BlockBuffer::pack(vector<ZipCodeRecord> recordList){
    // Maintain ascending ZIP code order.
    sort(recordList.begin(), recordList.end());

    records = "";
    count = 0;
    for(int i = 0; i < recordList.size(); i++){
        LengthIndicatedBuffer record;
        record.pack(recordList[i]);
        if(!addRecord(record)){
            records = "";
            count = 0;
            return false;
        }
    }
    return true;
}

void BlockBuffer::makeAvail(int nextAvail){
    clear();
    // Link the empty block to the next available block.
    next = nextAvail;
}

bool BlockBuffer::isAvail(){
    return count == 0;
}

int BlockBuffer::getCount(){
    return count;
}

int BlockBuffer::getPrev(){
    return prev;
}

int BlockBuffer::getNext(){
    return next;
}

void BlockBuffer::setPrev(int rbn){
    prev = rbn;
}

void BlockBuffer::setNext(int rbn){
    next = rbn;
}

int BlockBuffer::getHighestKey(){
    vector<int> keys = getKeys();
    if(keys.size() == 0){
        return -1;
    }
    return keys[keys.size() - 1];
}

vector<int> BlockBuffer::getKeys(){
    vector<int> keys;
    int pos = 0;
    LengthIndicatedBuffer record;
    while(record.readFromBlock(records, pos)){
        keys.push_back(record.getZipCode());
    }
    return keys;
}

int BlockBuffer::usedBytes(){
    return records.length();
}

int BlockBuffer::usableBytes(){
    // 4 for the count, 5 + 5 for the links, 1 for the newline
    return blockSize - 15;
}

bool BlockBuffer::isUnderfull(int minPercent){
    return usedBytes() * 100 < minPercent * usableBytes();
}
