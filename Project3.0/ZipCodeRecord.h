/** @file ZipCodeRecord.h
 * @brief One Zip Code record.
 */
#ifndef ZIPCODERECORD_H
#define ZIPCODERECORD_H
#include <string>
#include <vector>
using namespace std;

/** @brief Stores the fields of one Zip Code record. */
class ZipCodeRecord{
public:
    int zipCode;
    string placeName;
    string state;
    string county;
    double latitude;
    double longitude;

    /** @brief Constructor. */
    ZipCodeRecord();

    /** @brief Fills in the record from the fields.
     * @return false if something is missing or not a number.
     */
    bool setFields(vector<string> fields);

    /** @brief Returns the record as a comma separated line. */
    string toCSV();

    /** @brief Lets us sort records by zip code. */
    bool operator<(const ZipCodeRecord& other) const;
};

#endif
