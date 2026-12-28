# Credits and sources

Things this project leans on that it did not produce. Add to it when you use something new: a release with symbols, another
project's source, format documentation.

## Tools

- [decomp-template-msvc](https://github.com/opensagadev/decomp-template-msvc): this repository started as a copy of it. Its
  layout, checks and documentation come from [lij1](https://github.com/opensagadev/lij1),
  [saga-pc](https://github.com/opensagadev/saga-pc) and [lb1](https://github.com/wasdhjklxyz/lb1).
- [decomp-tools](https://github.com/opensagadev/decomp-tools): the matching tools and the compiler notes, written for
  saga-pc and lb1.
- [wibo](https://github.com/decompals/wibo) (decompals) runs the compiler; Ghidra (NSA) and
  [reccmp](https://github.com/isledecomp/reccmp) (isledecomp) are good for reading the original.

## Source and names

- [matohero](https://github.com/ChristopherJMiller/matohero) (Christopher Miller, GPL-3.0): the decompilation of the PC
  version of BIONICLE Heroes that `src/` started from, at commit
  [fd39233](https://github.com/ChristopherJMiller/matohero/tree/fd3923380cca0e96f50f7a143cdde5741a0cc308). Nearly all
  matched code here is his work. Each file that comes from it says so in its first line.
- bonkle: opensaga's own decompilation of the PlayStation 2 version (not public).
- [saga-pc](https://github.com/opensagadev/saga-pc) (GPL-3.0): a later game on the same engine. Several engine functions here
  take their exact statements from it.
- [lsw2](https://github.com/opensagadev/lsw2): LEGO Star Wars II for PC, built with nearly the same compiler. The same
  applies.
