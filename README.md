# msg_processor

A C program. It reads messages and masks in hex, checks the CRC-32, applies
the mask to the data and writes the result to a file.

## Build and run

```
make            # build program.out
./program.out   # read data_in.txt, write data_out.txt and log.txt
make test       # run the unit tests
make coverage   # run the unit tests and show line coverage
make clean
```

You need a C11 compiler and make. For the tests you also need the
[Check](https://libcheck.github.io/check/) library and pkg-config
(on macOS: `brew install check pkgconf`).

Run the program from its own folder. It looks for `data_in.txt` in the
current folder and writes `data_out.txt` and `log.txt` there.

## Input

`data_in.txt` has pairs of lines: a message and its mask. All data is in
ASCII hex:

```
mess=010A0011223344556677889962B1A5F1
mask=FFFFFFFF
```

| Field  | Size           | In the example         |
|--------|----------------|------------------------|
| type   | 1 byte         | `01`                   |
| length | 1 byte         | `0A`, 10 bytes of data |
| data   | 0 to 252 bytes | `00112233445566778899` |
| CRC-32 | 4 bytes        | `62B1A5F1`             |
| mask   | 4 bytes        | `FFFFFFFF`             |

## Processing

For each pair the program does four steps:

1. It checks the CRC-32 of the data.
2. It adds zero bytes to the data until the length is a multiple of 4.
3. It applies the mask to the even tetrads.
4. It calculates the CRC-32 of the new data.

## Output

The program writes `data_out.txt` again on every run. Each message gets one
block:

```
Message type: 01
Initial length: 0A
Initial data bytes: 00 11 22 33 44 55 66 77 88 99 
Initial CRC-32: 62B1A5F1
Modified length: 0C
Modified data bytes with mask: FF EE DD CC 44 55 66 77 77 66 FF FF 
Modified CRC-32: ECC94674
```

## Errors

The program writes an error to `data_out.txt` in the place of the message.
It also adds the error to `log.txt` with the time. A bad pair does not stop
the program: it goes on to the next pairs.

| Error                        | Reason                                 |
|------------------------------|----------------------------------------|
| `malformed message or mask`  | the line format is wrong or no mask    |
| `CRC-32 mismatch`            | the CRC-32 does not match the data     |
| `could not open data_in.txt` | no input file, or we cannot read it    |

The line format is wrong when the line has a wrong prefix, a character that
is not hex, a size different from the length field, or a length above 252.

A mask line must come after each message line. If it does not, the program
writes one error and continues from the next line. So one lost line does
not break the pairs after it.

## Decisions where the task is not clear

- **CRC-32 variant.** The task gives the polynomial `0x04C11DB7` and the
  initial value `0xFFFFFFFF`. The program takes the highest bit first and
  inverts the result. This variant is known as CRC-32/BZIP2: the CRC of
  `"123456789"` is `FC891918`. The example message fits this variant.
- **The CRC-32 covers only the data**, not the type and length bytes.
- **Length** is the number of data bytes. It does not count type, length
  and CRC-32.
- **A tetrad is 4 bytes.** The program counts tetrads from 0, so the mask
  goes to tetrads 0, 2, 4 and so on.
- **The mask is applied with XOR**, in the same byte order as in the file:
  the mask `01020304` changes a tetrad with the bytes `01 02 03 04`.
- **Padding zeros** go to the end of the data. The new length and the new
  CRC-32 include them.
- **A length above 252** is an error, because the data takes bytes 2...253
  of the message.

## Tests

`make test` runs 22 checks: CRC-32, padding, mask, input parsing and output
format. `make coverage` shows 100% line coverage for `io.c` and
`data_processor.c`. `main.c` and the logger have no unit tests. They were
checked by running the program.

## Performance

The test file has 5,000,000 pairs (1.3 GB). The computer is an Apple M4 Pro.
Both versions were built with `-O2`. "Before" is the 2024 version, commit
`887226b`.

|        | Before       | After        |
|--------|--------------|--------------|
| Memory | 1.4 GB, O(n) | 1.2 MB, O(1) |
| Time   | 105.3 s      | 62.6 s       |

- **Memory: O(n) before, O(1) now.** The old version read the whole file
  into memory, about 290 bytes for each pair. The new version keeps only one
  pair in memory, so the file size does not change the memory use.
- **Time: 1.7 times less.** Also, the new version checks and writes every
  message. The old version processed only the last one.
