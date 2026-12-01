/** @file HeaderBuffer.h
 * @brief Header record for our data files.
 */
#ifndef HEADERBUFFER_H
#define HEADERBUFFER_H
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/** @brief Name and type of a field. */
struct FieldInfo{
    string name; ///< Name of the data field.
    string type; ///< Data type of the field.
};

/** @brief Reads and writes the header record.
 * Used for the length indicated file and the blocked sequence set file.
 */
class HeaderBuffer{
public:
    // header values
    string fileStructureType; ///< Organization of the data file.
    int version; ///< File format version.
    int headerSize; ///< Total header size in bytes.
    int recordLengthBytes; ///< Width of the record length indicator.
    string sizeFormat; ///< Encoding used for size information.
    int blockSize; ///< Fixed block size in bytes.
    int minBlockCapacity; ///< Minimum block occupancy percentage.
    string indexFileName; ///< Name of the associated index file.
    string indexSchema; ///< Description of the index record format.
    int recordCount; ///< Total number of data records.
    int blockCount; ///< Total number of physical blocks.
    vector<FieldInfo> fields; ///< Names and types of data fields.
    int primaryKeyField; ///< Position of the primary key field.
    int availHead; ///< First available block RBN, or -1.
    int listHead; ///< First active block RBN, or -1.
    bool stale; ///< Stored stale-status flag.

    /**
     * @brief Initializes the header with default values.
     * @details Uses ASCII encoding, 512-byte blocks,
     * and a minimum block capacity of 50 percent.
     */
    HeaderBuffer();

    /**
     * @brief Reads and parses the file header.
     * @param file Input stream positioned at the start of the header.
     * @return True if the header is successfully read.
     */
    bool read(istream& file);

    /**
     * @brief Serializes and writes the header.
     * @param file Output stream positioned at the header location.
     * @details Calculates the header size before writing
     * the size prefix and metadata.
     */
    void write(ostream& file);

    /**
     * @brief Checks whether the file uses a blocked sequence set.
     * @return True if the structure type starts with BlockedSequenceSet.
     */
    bool isBlocked();

    /**
     * @brief Retrieves the names of all defined fields.
     * @return Vector of field names in their stored order.
     */
    vector<string> getFieldNames();

private:
    /**
     * @brief Converts header metadata into key-value text.
     * @return Formatted header text without the size prefix.
     */
    string makeHeaderText();
};

/**
 * @brief Formats an integer using leading zeros.
 * @param value Integer to format.
 * @param width Minimum width of the resulting string.
 * @return Zero-padded numeric string.
 * @note Negative values retain their leading minus sign.
 */
string padNumber(int value, int width);

#endif
