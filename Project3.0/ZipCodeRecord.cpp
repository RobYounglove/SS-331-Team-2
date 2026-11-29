/** @file ZipCodeRecord.cpp
 * @brief Implements the Zip Code record.
 */
#include "ZipCodeRecord.h"
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

ZipCodeRecord::ZipCodeRecord(){
    zipCode = 0;
    placeName = "";
    state = "";
    county = "";
    latitude = 0;
    longitude = 0;
}

bool ZipCodeRecord::setFields(vector<string> fields){
    if(fields.size() < 6){
        return false;
    }

    // zip, lat and long have to be there (county can be blank)
    if(fields[0] == "" || fields[4] == "" || fields[5] == ""){
        return false;
    }

    // atoi/atof just give 0 if it isn't a number, so check the zip by hand
    for(int i = 0; i < fields[0].length(); i++){
        if(!isdigit(fields[0][i])){
            return false;
        }
    }

    zipCode = atoi(fields[0].c_str());
    placeName = fields[1];
    state = fields[2];
    county = fields[3];
    latitude = atof(fields[4].c_str());
    longitude = atof(fields[5].c_str());

    return true;
}

string ZipCodeRecord::toCSV(){
    // setprecision(10) so it doesn't cut off digits like -131.6478
    stringstream ss;
    ss << setprecision(10) << zipCode << "," << placeName << "," << state << ","
       << county << "," << latitude << "," << longitude;
    return ss.str();
}

bool ZipCodeRecord::operator<(const ZipCodeRecord& other) const{
    return zipCode < other.zipCode;
}
