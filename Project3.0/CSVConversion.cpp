/** @file CSVConversion.cpp
 * @brief Converts the CSV file into a length indicated file with a header record.
 *
 * Usage: CsvToLI -i input.csv -o output.li.txt
 */
#include "HeaderBuffer.h"
#include "LengthIndicatedBuffer.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

/** @brief Prints how to use the program. */
void printUsage(){
    cout << "Usage: CsvToLI -i input.csv -o output.li.txt" << endl;
    cout << "  -i  CSV file to read (default us_postal_codes.csv)" << endl;
    cout << "  -o  file to make (default us_postal_codes.li.txt)" << endl;
}

/** @brief Reads the CSV and writes the length indicated file. */
int main(int argc, char* argv[]){
    string inputName = "us_postal_codes.csv";
    string outputName = "us_postal_codes.li.txt";

    for(int i = 1; i < argc; i++){
        string arg = argv[i];
        if(arg == "-i" && i + 1 < argc){
            i++;
            inputName = argv[i];
        }
        else if(arg == "-o" && i + 1 < argc){
            i++;
            outputName = argv[i];
        }
        else{
            cout << "Error: bad option " << arg << endl;
            printUsage();
            return 1;
        }
    }

    ifstream csv(inputName, ios::binary);
    if(!csv.is_open()){
        cout << "Error: could not open " << inputName << endl;
        return 1;
    }

    // the first line has the field names
    string line;
    if(!getline(csv, line)){
        cout << "Error: " << inputName << " is empty" << endl;
        return 1;
    }
    if(line != "" && line.back() == '\r'){
        line.pop_back();
    }

    HeaderBuffer header;
    stringstream ss(line);
    string name;
    while(getline(ss, name, ',')){
        FieldInfo field;
        field.name = name;
        if(name == "Zip Code"){
            field.type = "int";
        }
        else if(name == "Lat" || name == "Long"){
            field.type = "double";
        }
        else{
            field.type = "string";
        }
        header.fields.push_back(field);
    }

    ofstream output(outputName, ios::binary);
    if(!output.is_open()){
        cout << "Error: could not create " << outputName << endl;
        return 1;
    }

    // we don't know the record count yet, so write the header now
    // and write it again at the end (it stays the same size)
    header.write(output);

    LengthIndicatedBuffer record;
    int count = 0;
    while(getline(csv, line)){
        record.pack(line);
        if(record.getRecord() != ""){
            record.write(output);
            count++;
        }
    }

    header.recordCount = count;
    output.seekp(0);
    header.write(output);

    csv.close();
    output.close();

    cout << "Wrote " << count << " records to " << outputName << endl;
    return 0;
}
