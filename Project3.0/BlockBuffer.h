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

    /**
     * @brief Reads a block from the sequence set file.
     * @param file Input stream for the sequence set.
     * @param rbn Relative block number.
     * @param header Header containing file layout information.
     * @return True if the block was successfully read.
     */
    bool read(istream& file, int rbn, HeaderBuffer& header);

    /**
     * @brief Writes a fixed-size block to the sequence set file.
     * @param file Output stream for the sequence set.
     * @param rbn Relative block number.
     * @param header Header containing file layout information.
     * @return True if the write succeeds.
     */
    bool write(ostream& file, int rbn, HeaderBuffer& header);

    /**
     * @brief Checks whether a packed record fits in the block.
     * @param record Length-indicated record buffer.
     * @return True if sufficient space is available.
     */
    bool fits(LengthIndicatedBuffer& record);

    /** @brief Adds a record to the end of the block (records have to be added in order).
     * @param record Record buffer to append.
     * @return True on success, false if insufficient space exists.
     */
    bool addRecord(LengthIndicatedBuffer& record);

    /**
     * @brief Unpacks and sorts the records stored in the block.
     * @param recordList Output vector containing unpacked records.
     * @return True if all expected records are unpacked.
     */
    bool unpack(vector<ZipCodeRecord>& recordList);

    /** @brief Puts these records in the block (doesn't change the links).
     * @param recordList Records to sort and pack.
     * @return True if all records fit, false otherwise.
     * @note A failed operation clears the packed records.
     */
    bool pack(vector<ZipCodeRecord> recordList);

    /** @brief Makes this an avail block.
     * @param nextAvail Next block on the avail list.
     */
    void makeAvail(int nextAvail);

    /** @brief Returns true if it's an avail block. */
    bool isAvail();

    /** @brief Gets the number of stored records.
     * @return Record count.
     */
    int getCount();
    /** @brief Gets the previous block link.
     * @return Previous RBN, or -1 if none.
     */
    int getPrev();
    /** @brief Gets the next block link.
     * @return Next RBN, or -1 if none.
     */
    int getNext();
    /** @brief Updates the previous block link.
     * @param rbn Previous relative block number.
     */
    void setPrev(int rbn);
    /** @brief Updates the next block link.
     * @param rbn Next relative block number.
     */
    void setNext(int rbn);

    /**
     * @brief Retrieves the highest ZIP code in a sorted block.
     * @return Last stored ZIP code, or -1 if no keys exist.
     */
    int getHighestKey();

    /** @brief Returns all the zip codes in the block (for the dumps). */
    vector<int> getKeys();

    /** @brief Bytes the records are using. */
    int usedBytes();

    /** @brief Bytes the records can use (block size minus the 15 byte overhead). */
    int usableBytes();

    /**
     * @brief Checks whether block occupancy is below the minimum.
     * @param minPercent Minimum occupancy percentage.
     * @return True if the block is below the specified capacity.
     */
    bool isUnderfull(int minPercent);

private:
    int blockSize; ///< Total block size in bytes.
    int count; ///< Number of stored records.
    int prev; ///< Previous relative block number.
    int next; ///< Next active or available block number.
    string records; ///< Concatenated length-indicated records.
};

#endif
