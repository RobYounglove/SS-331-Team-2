/** @file HeaderBuffer.cpp
 * @brief Implements the header buffer.
 * @details Handles serialization and parsing of metadata for
 * length-indicated and blocked sequence set files.
 * Numeric metadata uses padded ASCII values where applicable.
 */
#include "HeaderBuffer.h"
#include <cstdlib>
#include <iomanip>
#include <map>
#include <sstream>

string padNumber(int value, int width){
    // negative numbers (only -1 for "no block") get the minus sign first, like -0001
    if(value < 0){
        return "-" + padNumber(-value, width - 1);
    }
    // Format the number with leading zeros.
    stringstream ss;
    ss << setw(width) << setfill('0') << value;
    return ss.str();
}

HeaderBuffer::HeaderBuffer(){
    fileStructureType = "LengthIndicated,CommaSeparatedFields";
    version = 1;
    headerSize = 0;
    recordLengthBytes = 4;
    sizeFormat = "ASCII";
    blockSize = 512;
    minBlockCapacity = 50;
    indexFileName = "";
    indexSchema = "HighestKey:int:5,RBN:int:5;one pair per line;space separated";
    recordCount = 0;
    blockCount = 0;
    primaryKeyField = 1;
    availHead = -1;
    listHead = -1;
    stale = false;
}

bool HeaderBuffer::isBlocked(){
    return fileStructureType.find("BlockedSequenceSet") == 0;
}

vector<string> HeaderBuffer::getFieldNames(){
    vector<string> names;
    for(int i = 0; i < fields.size(); i++){
        names.push_back(fields[i].name);
    }
    return names;
}

string HeaderBuffer::makeHeaderText(){
    stringstream ss;
    ss << "FileStructureType=" << fileStructureType << "\n";
    ss << "Version=" << padNumber(version, 4) << "\n";
    ss << "HeaderSize=" << padNumber(headerSize, 5) << "\n";
    ss << "RecordLengthBytes=" << recordLengthBytes << "\n";
    ss << "SizeFormat=" << sizeFormat << "\n";

    // the length indicated file doesn't have blocks or an index
    if(isBlocked()){
        ss << "BlockSize=" << padNumber(blockSize, 5) << "\n";
        ss << "MinBlockCapacity=" << padNumber(minBlockCapacity, 3) << "\n";
        ss << "IndexFileName=" << indexFileName << "\n";
        ss << "IndexSchema=" << indexSchema << "\n";
    }

    // Store the total number of records.
    ss << "RecordCount=" << padNumber(recordCount, 10) << "\n";

    if(isBlocked()){
        ss << "BlockCount=" << padNumber(blockCount, 5) << "\n";
    }

    ss << "FieldCount=" << padNumber(fields.size(), 2) << "\n";
    for(int i = 0; i < fields.size(); i++){
        ss << "Field" << i + 1 << "=" << fields[i].name << ":" << fields[i].type << "\n";
    }
    ss << "PrimaryKeyField=" << primaryKeyField << "\n";

    if(isBlocked()){
        ss << "AvailHead=" << padNumber(availHead, 5) << "\n";
        ss << "ListHead=" << padNumber(listHead, 5) << "\n";
    }

    if(stale){
        ss << "Stale=1\n";
    }
    else{
        ss << "Stale=0\n";
    }
    return ss.str();
}

void HeaderBuffer::write(ostream& file){
    // the first line is the header size (5 digits + newline = 6 bytes)
    // all the numbers are padded so the size doesn't change when we rewrite it
    headerSize = 6 + makeHeaderText().length();
    file << padNumber(headerSize, 5) << "\n" << makeHeaderText();
}

bool HeaderBuffer::read(istream& file){
    // read the size first so we know how much more to read
    char sizeText[7] = "";
    if(!file.read(sizeText, 6)){
        cout << "Error: file is too short to have a header" << endl;
        return false;
    }

    // Convert the ASCII size prefix into a byte count.
    headerSize = atoi(sizeText);
    if(headerSize <= 6){
        cout << "Error: bad header size " << sizeText << endl;
        return false;
    }

    string text(headerSize - 6, ' ');
    if(!file.read(&text[0], headerSize - 6)){
        cout << "Error: header is cut off" << endl;
        return false;
    }

    // split each line at the = and save it in a map
    map<string, string> values;
    stringstream ss(text);
    string line;
    while(getline(ss, line)){
        int equals = line.find('=');
        if(equals > 0){
            values[line.substr(0, equals)] = line.substr(equals + 1);
        }
    }

    if(values["FileStructureType"] == ""){
        cout << "Error: header doesn't have a FileStructureType" << endl;
        return false;
    }

    // Restore metadata shared by both file structures.
    fileStructureType = values["FileStructureType"];
    version = atoi(values["Version"].c_str());
    recordLengthBytes = atoi(values["RecordLengthBytes"].c_str());
    sizeFormat = values["SizeFormat"];
    recordCount = atoi(values["RecordCount"].c_str());
    primaryKeyField = atoi(values["PrimaryKeyField"].c_str());
    stale = (values["Stale"] == "1");

    // Restore metadata specific to blocked sequence sets.
    if(isBlocked()){
        blockSize = atoi(values["BlockSize"].c_str());
        minBlockCapacity = atoi(values["MinBlockCapacity"].c_str());
        indexFileName = values["IndexFileName"];
        indexSchema = values["IndexSchema"];
        blockCount = atoi(values["BlockCount"].c_str());
        availHead = atoi(values["AvailHead"].c_str());
        listHead = atoi(values["ListHead"].c_str());
    }

    // fields are like Field1=Zip Code:int
    fields.clear();
    int fieldCount = atoi(values["FieldCount"].c_str());
    for(int i = 1; i <= fieldCount; i++){
        string value = values["Field" + to_string(i)];
        int colon = value.find(':');
        FieldInfo field;
        field.name = value.substr(0, colon);
        field.type = value.substr(colon + 1);
        fields.push_back(field);
    }

    return true;
}
