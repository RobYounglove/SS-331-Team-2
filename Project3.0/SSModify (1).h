#ifndef SSMODIFY_H
#define SSMODIFY_H
#include "BlockBuffer.h"
#include "SequenceSet.h"
int getAvailBlock();

void addtoAvailList(int blockNum);

void Redistribute(int blockNum, int siblingBLockNum, bool isLeftSibling);

bool BlockBuffer::InsertRecord(const ZipCodeRecord &rec);

bool BlockBuffer::DeleteRecord(const ZipCodeRecord &rec);

bool BlockBuffer::Underflow();

bool SequenceSet::SplitBlock(int blockNum, const ZipCodeRecord &rec);

bool SequenceSet::MergeBlock(int blockNum, const ZipCodeRecord &rec);

bool SequenceSet::AddRecord(const ZipCodeRecord &rec);

bool SequenceSet::DeleteRecord(const ZipCodeRecord &rec);

#endif // SSMODIFY_H