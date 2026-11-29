# Zip Code Group Project 3.0 - Preliminary Test Plan

CS 331 - SS-331 Team 2

## Plan

We'll test with two setups:

1. The full file (40,933 records) with the default 512 byte blocks
2. A small file with 23 Minnesota zip codes (56301 - 56326) and 320 byte blocks. That's about 6 records per block, so the whole dump fits on one screen.

We'll save all the output with a PowerShell transcript for the script file.

## Creating the files

- Run CsvToLI on the CSV. Check that the header says 40933 records and 6 fields, and that the length in front of each record matches the record.
- Run SSCreate on the full file. Check the header values, that the keys are in order across all the blocks, and that the record counts add up to 40933.
- Run SSCreate on the small file with `-b 320`. We expect 4 blocks:

```
List Head: 0
Avail Head: -1
-1  56301 56302 56303 56304 56307 56308  1
 0  56309 56310 56311 56312 56313 56314  2
 1  56315 56316 56317 56318 56319 56320  3
 2  56321 56323 56324 56325 56326        -1
```

- Try bad arguments (missing file, no block size after -b) and make sure it prints an error.

## Project 1.0 again

Run SSExtrema on the full sequence set file and compare it to our Project 1.0 output with `fc`. The table should come out the same.

## Search

`SSSearch -d us_postal_codes.ss.txt -Z56301 -Z00501 -Z99950 -Z90210 -Z56305 -Z99999`

- 56301, 00501, 99950 and 90210 are real zip codes, so they should print their records (00501 is the first key in the file and 99950 is the last)
- 56305 and 99999 aren't in the file, so they should print a not found message. For 56305 the program still has to read and unpack the block before it says that.

## Adding and deleting (small file)

These run in order, and each one uses the file left by the one before it. After each step we'll run both dumps and the index dump.

1. **Add with no split:** add 56327. It should go into the last block, which has room.
2. **Delete with no redistribution:** delete 56302 and 56303. Block 0 should still be over 50%.
3. **Delete with redistribution:** delete 56304. Block 0 goes under 50% but can't merge with block 1 because they won't fit in one block, so records get moved over from block 1 instead.
4. **Delete with merge:** delete 56301 (another redistribution), then delete 56308. Now blocks 0 and 1 fit together, so block 1 should get merged into block 0 and go onto the avail list.
5. **Add with split using the avail list:** add 56328. The last block is full, so it splits and the new block should be RBN 1 from the avail list. After this the physical and logical dumps should be different.
6. **Add with split and no avail block:** add 56308 back. Block 0 splits and the new block gets added to the end of the file.

Also:
- add a zip that's already in the file, which should say duplicate
- delete a zip that isn't there, which should say not found

## Default block size

If we have time, we'll also do the same add/delete steps on the small file with 512 byte blocks.
