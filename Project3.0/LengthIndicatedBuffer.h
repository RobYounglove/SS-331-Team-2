/** @file LengthIndicatedBuffer.h
 * @brief Buffer for length indicated records.
 */
#ifndef LENGTHINDICATEDBUFFER_H
#define LENGTHINDICATEDBUFFER_H
#include "ZipCodeBuffer.h"
#include "ZipCodeRecord.h"
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/** @brief Reads and writes one length indicated record at a time. */
class LengthIndicatedBuffer{
public:

    /** @brief Constructor. */
    LengthIndicatedBuffer();

    /** @brief Reads the next record.
     * @param file Input file.
     * @return false at end of file or bad record.
     */
    bool read(istream& file);

    /** @brief Reads a record from inside a block.
     * @param block The records in the block.
     * @param pos Where to start. Gets moved to the next record.
     * @return false if there isn't a record there.
     */
    bool readFromBlock(string block, int& pos);

    /** @brief Unpacks the record into a Buffer.
     * @param buffer Buffer to fill.
     * @param fieldNames Field names in order.
     * @return false if the record is missing data.
     */
    bool unpack(Buffer& buffer, vector<string> fieldNames);

    /** @brief Unpacks the record into a ZipCodeRecord. */
    bool unpack(ZipCodeRecord& zipRecord);

    /** @brief Stores a record.
     * @param line Comma separated fields.
     */
    void pack(string line);

    /** @brief Stores a ZipCodeRecord. */
    void pack(ZipCodeRecord zipRecord);

    /** @brief Writes the record with its length.
     * @param file Output file.
     */
    void write(ostream& file);

    /** @brief Returns the record with the length in front, like 0042... */
    string getPacked();

    /** @brief Returns the size of the record plus its 4 digit length. */
    int getPackedSize();

    /** @brief Returns the record. */
    string getRecord();

    /** @brief Returns the record's fields. */
    vector<string> getFields();

    /** @brief Returns the zip code (first field), -1 if it's bad. */
    int getZipCode();

private:
    string record; // Current record.
};

#endif
