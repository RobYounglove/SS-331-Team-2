#include <iostream>
#include "SSModify.h"

int getAvailBlock() {
    if (header.AvailHead == -1) {
        int newBlockNum = header.BlockCount++;
        WriteHeader(); // Update the header with the new BlockCount
        return newBlockNum;
    }
    int blockNum = header.AvailHead;

    BlockBuffer block;
    block.ReadBlock(blockNum);

    header.AvailHead = block.GetNextAvailBlock();
    WriteHeader(); // Update the header with the new AvailHead
    return blockNum;
}

void addtoAvailList(int blockNum) {
    BlockBuffer block;

    block.clear();

    block.setCount(0);

    block.setNextAvailBlock(header.AvailHead);

    block.WriteBlock(blockNum);

    header.AvailHead = blockNum;
    WriteHeader();
}

void Redistribute(int blockNum, int siblingBLockNum, bool isLeftSibling) {
    if (isLeftSibling) {
        // Move records from left sibling to current block
        BlockBuffer leftSibling;
        leftSibling.ReadBlock(siblingBLockNum);

        BlockBuffer currentBlock;
        currentBlock.ReadBlock(blockNum);

        // Move the last record from the left sibling to the current block
        ZipCodeRecord recordToMove = leftSibling.GetLastRecord();
        leftSibling.RemoveLastRecord();
        currentBlock.AddRecord(recordToMove);

        // Update the blocks in the file
        leftSibling.WriteBlock(siblingBLockNum);
        currentBlock.WriteBlock(blockNum);
    } else {
        // Move records from right sibling to current block
        BlockBuffer rightSibling;
        rightSibling.ReadBlock(siblingBLockNum);

        BlockBuffer currentBlock;
        currentBlock.ReadBlock(blockNum);

        // Move the first record from the right sibling to the current block
        ZipCodeRecord recordToMove = rightSibling.GetFirstRecord();
        rightSibling.RemoveFirstRecord();
        currentBlock.AddRecord(recordToMove);

        // Update the blocks in the file
        rightSibling.WriteBlock(siblingBLockNum);
        currentBlock.WriteBlock(blockNum);
    }
}

bool BlockBuffer::InsertRecord(const ZipCodeRecord &rec) {
    // Find the first record whose key is >= rec.key
    auto pos = std::lower_bound(
    records.begin(),
    records.end(),
    rec,
    [](const ZipCodeRecord& a,
       const ZipCodeRecord& b)
    {
        return a.zipCode < b.zipCode;
    });

    // If the record already exists, return false
    if (pos != records.end() && pos->zipCode == rec.zipCode) {
        return false; // Record already exists
    }
    // Include any per-record length prefix or slot offset table overhead as needed. Update the blocks metadata (e.g., record count, free space) accordingly.
    const size_t newSize = usedBytes + serializedSize(rec) + sizeof(uint16_t); // Assuming 2 bytes for length prefix
    if (newSize > BLOCK_SIZE) {
        return false; // Not enough space in the block
    
    }
    records.insert(pos, rec);
    return true;
}   

bool BlockBuffer::DeleteRecord(const ZipCodeRecord &rec) {
    // Search for the record with the matching key
    auto pos = std::find_if(records.begin(), records.end(), [&rec](const ZipCodeRecord &record) {
        return record.zipCode == rec.zipCode;
    });

    if (pos != records.end()) { 
        records.erase(pos);
        return true;
    }
    return false;
}

bool BlockBuffer::Underflow() {
    // Implementation for underflow
    if (records.size() < MIN_RECORDS) {
        return true; // Block is underflowing
    }
    return false; // Block is not underflowing
}

bool SequenceSet::SplitBlock(int blockNum, const ZipCodeRecord &rec) {
int newBlockNum = getAvailBlock();

    BlockBuffer oldBlock;
    oldBlock.ReadBlock(blockNum);

    std::vector<ZipCodeRecord> all = oldBlock.records;

    auto pos = std::lower_bound(
        all.begin(),
        all.end(),
        rec,
        [](const ZipCodeRecord& a, const ZipCodeRecord& b)
        {
            return a.zipCode < b.zipCode;
        });

    all.insert(pos, rec);

    int mid = all.size() / 2;

    std::vector<ZipCodeRecord> leftRecords(
        all.begin(),
        all.begin() + mid);

    std::vector<ZipCodeRecord> rightRecords(
        all.begin() + mid,
        all.end());

    BlockBuffer leftBlock(header.BlockSize);
    BlockBuffer rightBlock(header.BlockSize);

    leftBlock.pack(leftRecords);
    rightBlock.pack(rightRecords);

    int originalNext = oldBlock.next;

    leftBlock.prev = oldBlock.prev;
    leftBlock.next = newBlockNum;

    rightBlock.prev = blockNum;
    rightBlock.next = originalNext;

    leftBlock.WriteBlock(blockNum);
    rightBlock.WriteBlock(newBlockNum);

    if (originalNext != -1)
    {
        BlockBuffer nextBlock;
        nextBlock.ReadBlock(originalNext);

        nextBlock.prev = newBlockNum;

        nextBlock.WriteBlock(originalNext);
    }

    index.update(
        blockNum,
        leftRecords.back().zipCode);

    index.insert(
        rightRecords.back().zipCode,
        newBlockNum);

    out << "Split block "
        << blockNum
        << " into blocks "
        << blockNum
        << " and "
        << newBlockNum
        << std::endl;

    return true;
}

bool SequenceSet::MergeBlock(int leftBlockNum, int rightBlockNum) {
    BlockBuffer left;
    BlockBuffer right;

    left.ReadBlock(leftBlockNum);
    right.ReadBlock(rightBlockNum);

    if (left.usedBytes() + right.usedBytes() >
        header.BlockSize)
    {
        return false;
    }

    std::vector<ZipCodeRecord> mergedRecords =
        left.records;

    mergedRecords.insert(
        mergedRecords.end(),
        right.records.begin(),
        right.records.end());

    BlockBuffer mergedBlock(header.BlockSize);

    mergedBlock.pack(mergedRecords);
    index.update(
        leftBlockNum,
        mergedRecords.back().zipCode);
    mergedBlock.prev = left.prev;
    mergedBlock.next = right.next;

    mergedBlock.WriteBlock(leftBlockNum);

    if (right.next != -1)
    {
        BlockBuffer nextBlock;

        nextBlock.ReadBlock(right.next);

        nextBlock.prev = leftBlockNum;

        nextBlock.WriteBlock(right.next);
    }

    int rightHighestKey =
        right.records.back().zipCode;

    index.remove(rightHighestKey);

    addtoAvailList(rightBlockNum);

    out << "Merged blocks "
        << leftBlockNum
        << " and "
        << rightBlockNum
        << std::endl;

    return true;
}

bool SequenceSet::AddRecord(const ZipCodeRecord &rec) {
    int blockNum = FindBlock(rec.zipCode);

    BlockBuffer block;

    block.ReadBlock(blockNum);

    if (block.InsertRecord(rec))
    {
        block.WriteBlock(blockNum);

        UpdateIndex(
            blockNum,
            rec.zipCode);

        return true;
    }

    return SplitBlock(
        blockNum,
        rec);
}

bool SequenceSet::DeleteRecord(const ZipCodeRecord &rec) {
    int blockNum =
        FindBlock(rec.zipCode);

    BlockBuffer block;

    block.ReadBlock(blockNum);

    if (!block.DeleteRecord(rec))
    {
        return false;
    }

    block.WriteBlock(blockNum);

    if (!block.Underflow())
    {
        UpdateIndex(blockNum);

        return true;
    }

    int siblingBlockNum =
        FindSibling(blockNum);

    if (siblingBlockNum == -1)
    {
        UpdateIndex(blockNum);

        return true;
    }

    bool isLeftSibling =
        (siblingBlockNum < blockNum);

    if (!MergeBlock(
            std::min(blockNum, siblingBlockNum),
            std::max(blockNum, siblingBlockNum)))
    {
        Redistribute(
            blockNum,
            siblingBlockNum,
            isLeftSibling);
    }

    UpdateIndex(blockNum);

    return true;
}

int SequenceSet::FindSibling(int blockNum) {
    BlockBuffer block;

    block.ReadBlock(blockNum);

    if (block.prev != -1)
    {
        return block.prev;
    }

    if (block.next != -1)
    {
        return block.next;
    }

    return -1;
}

int main() {
    SequenceSet ss(dataFile);

    //additions
    while(readCsvRecord(addFile, rec))
{
    ss.AddRecord(rec);
}

while(readZip(deleteFile, zip))
{
    ss.DeleteRecord(
        ZipCodeRecord(zip));
}

    ss.Close();
}