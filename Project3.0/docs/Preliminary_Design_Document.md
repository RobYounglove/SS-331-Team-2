# Zip Code Group Project 3.0 - Preliminary Design

CS 331 - SS-331 Team 2

## Overview

For this project we are taking the length indicated file from Project 2.0 and turning it into a blocked sequence set. Records get stored in sorted order inside fixed size blocks, and the blocks are linked together with previous/next RBNs. We also make a simple index that stores the highest key in each block and its RBN, so a search only has to read one block.

This is our preliminary design, so some of it will probably change once we start coding.

## Reusing our old code

- `Buffer` (ZipCodeBuffer) - still does the Project 1.0 state extremes table. We just feed it records from the blocks now instead of the CSV.
- `LengthIndicatedBuffer` - this becomes our record buffer. We need to add a way to read/write a record from inside a block string and unpack it into a record object.
- `CSVConversion.cpp` - the `FileHeader` struct gets turned into a `HeaderBuffer` class that can read and write the header. (It also doesn't compile right now because `Fieldinfo` is declared after it's used, so we have to fix that.)
- `Index` and `Search` from Project 2.0 stay the same.

## File layout

Everything is written in ASCII so we can open the files in Notepad and turn them in as .txt.

**Header record** - first 5 characters are the header size, then `Key=Value` lines:

```
FileStructureType=BlockedSequenceSet,CommaSeparatedFields,LengthIndicatedRecords
Version=1
HeaderSize=...
RecordLengthBytes=4
SizeFormat=ASCII
BlockSize=512
MinBlockCapacity=50
IndexFileName=us_postal_codes.idx.txt
IndexSchema=HighestKey RBN (one pair per line)
RecordCount=40933
BlockCount=...
FieldCount=6
Field1=ZipCode:int ... Field6=Longitude:double
PrimaryKeyField=1
AvailHead=-1
ListHead=0
Stale=0
```

We plan to pad the numbers to a fixed width so the header stays the same size when the counts change.

**Blocks** - every block is BlockSize bytes (512 by default). Block n is at offset `HeaderSize + n * BlockSize`.

- Active block: record count (4 chars), previous RBN (5), next RBN (5), then the records in key order (each one has a 4 digit length in front), then blanks to fill the block.
- Avail block: count of 0000, next avail RBN, and the rest is blanks.

Since the records are different lengths we are measuring "full" and "50% capacity" in bytes, not number of records.

**Index file** - a short header line and then one `highestKey RBN` pair per line. In memory we'll keep it in a `map<int,int>`.

## Classes

- `ZipCodeRecord` - zip, place, state, county, lat, long
- `LengthIndicatedBuffer` - record buffer, packs/unpacks fields
- `BlockBuffer` - holds one block, reads/writes it by RBN, unpacks records into a sorted vector of `ZipCodeRecord`
- `HeaderBuffer` - reads/writes the header
- `SimpleIndex` - builds, reads, writes, searches and dumps the index
- `SequenceSet` - creates the file, search, add, delete, the two dumps, and the avail list

## Adding and deleting

**Add:** find the block with the index (if the key is bigger than everything it goes in the last block). If the record fits, insert it in order. If it doesn't fit, split the block. The new block comes off the avail list if there is one, otherwise it gets added to the end of the file. Half the records move to the new block and it gets linked in after the old one. Then update the index and log the split.

**Delete:** find the block and remove the record. If the block drops below the minimum capacity:
1. merge with the next block if both fit in one block (the right block gets cleared and goes on the avail list)
2. if that doesn't fit, try merging into the previous block
3. otherwise redistribute records between the block and its neighbor

Log any merge or redistribution and any index change.

## Programs

We're using Visual Studio. Rough plan for the programs:

- `CsvToLI -i us_postal_codes.csv -o us_postal_codes.li.txt`
- `SSCreate -i us_postal_codes.li.txt -o us_postal_codes.ss.txt -x us_postal_codes.idx.txt -b 512 -m 50`
- `SSDump -d file -physical -logical -index`
- `SSExtrema -d file` (Project 1.0 again)
- `SSSearch -d file -Z56301 -Z56302 ...`
- `SSModify -d file -a adds.csv -r deletes.txt`

The block size and min capacity get saved in the header, so after the file is created the other programs read them from there.

The dumps will use the format from the assignment (List Head, Avail Head, then `RBN keys RBN` for each block). The physical one goes in RBN order and the logical one follows the next links.

## Who is doing what

1. **Header, blocks and creating the file** - `HeaderBuffer`, fixing `CSVConversion.cpp`, CsvToLI, `BlockBuffer`, the record buffer changes, and SSCreate. (Jacob)
2. **Index, search and dumps** - `SimpleIndex`, the index file and index dump, SSSearch, the physical/logical dumps, and SSExtrema.
3. **Add and delete** - splits, merges, redistribution, the avail list, and SSModify.
4. **Doxygen comments** - goes through all the .h and .cpp files adding Doxygen tags, updates the Doxyfile, and makes the Doxygen PDF.

Everyone helps with the user guide and the final test document.
