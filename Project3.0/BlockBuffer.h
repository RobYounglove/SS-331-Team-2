/** @file BlockBuffer.h
 * @brief Buffer for one block of the sequence set file.
 */
#ifndef BLOCKBUFFER_H
#define BLOCKBUFFER_H
#include "HeaderBuffer.h"
#include "LengthIndicatedBuffer.h"
#include "ZipCodeRecord.h"
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/** @brief Holds one block.
 *
 * Active block: count (4) + prev RBN (5) + next RBN (5) + records + blanks + newline
 * Avail block:  0000 + next avail RBN (5) + blanks + newline
 *
 * Block n is at HeaderSize + n * BlockSize in the file.
 */
class BlockBuffer{
public:
    /** @brief Constructor.
     * @param size Block size in bytes.
     */
    BlockBuffer(int size);

    /** @brief Empties the block and sets the links to -1. */
    void clear();

    /** @brief Reads block number rbn from the file. */
    bool read(istream& file, int rbn, HeaderBuffer& header);

    /** @brief Writes the block to block number rbn in the file. */
    bool write(ostream& file, int rbn, HeaderBuffer& header);

    /** @brief Returns true if the record fits in the block. */
    bool fits(LengthIndicatedBuffer& record);

    /** @brief Adds a record to the end of the block (records have to be added in order).
     * @return false if it doesn't fit.
     */
    bool addRecord(LengthIndicatedBuffer& record);

    /** @brief Unpacks all the records in the block into a sorted vector. */
    bool unpack(vector<ZipCodeRecord>& recordList);

    /** @brief Puts these records in the block (doesn't change the links).
     * @return false if they don't all fit.
     */
    bool pack(vector<ZipCodeRecord> recordList);

    /** @brief Makes this an avail block.
     * @param nextAvail Next block on the avail list.
     */
    void makeAvail(int nextAvail);

    /** @brief Returns true if it's an avail block. */
    bool isAvail();

    int getCount();
    int getPrev();
    int getNext();
    void setPrev(int rbn);
    void setNext(int rbn);

    /** @brief Returns the biggest zip code in the block. */
    int getHighestKey();

    /** @brief Returns all the zip codes in the block (for the dumps). */
    vector<int> getKeys();

    /** @brief Bytes the records are using. */
    int usedBytes();

    /** @brief Bytes the records can use (block size minus the 15 byte overhead). */
    int usableBytes();

    /** @brief Returns true if the block is less than minPercent full. */
    bool isUnderfull(int minPercent);

private:
    int blockSize;
    int count;
    int prev;
    int next;
    string records; // all the records in the block put together
};

#endif
