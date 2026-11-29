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
    string name;
    string type;
};

/** @brief Reads and writes the header record.
 * Used for the length indicated file and the blocked sequence set file.
 */
class HeaderBuffer{
public:
    // header values
    string fileStructureType;
    int version;
    int headerSize;
    int recordLengthBytes;
    string sizeFormat;
    int blockSize;
    int minBlockCapacity;
    string indexFileName;
    string indexSchema;
    int recordCount;
    int blockCount;
    vector<FieldInfo> fields;
    int primaryKeyField;
    int availHead;
    int listHead;
    bool stale;

    /** @brief Constructor, sets the default values. */
    HeaderBuffer();

    /** @brief Reads the header from the start of the file. */
    bool read(istream& file);

    /** @brief Writes the header to the file. */
    void write(ostream& file);

    /** @brief Returns true if it's a blocked sequence set file. */
    bool isBlocked();

    /** @brief Returns the field names. */
    vector<string> getFieldNames();

private:
    string makeHeaderText();
};

/** @brief Adds zeros to the front of a number, ex. 7 -> 00007 */
string padNumber(int value, int width);

#endif
