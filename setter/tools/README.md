This directory contains the scripts that create the distribution disc images in `diskimgs/`.

They need Python 3.10 or older (`makecd.py` uses the `binhex` module, removed in Python 3.11), git and `unar`.

## CD-ROM

    ./makecd.py [output.iso]

Creates `diskimgs/cdrom.iso` (or the given file) with:

- `binaries/`: every file in `binaries/`, in a folder for each operating system, plus the RISC OS build from
  `projects/make/riscos`. The Mac OS programs are stored as real Mac files: the BinHex and MacBinary files are
  decoded, and the StuffIt archives are expanded with `unar`. The Retro68 build is left out, as it does not ask for
  the target.
- `source/`: the source as committed in `HEAD`, uncompressed, without `binaries/` and `diskimgs/`.
- `diskimgs/`: the floppy disk images.
- `README.TXT`, from `cdreadme.txt`.

`mkiso.py` writes the ISO 9660 image, with these extensions:

- Rock Ridge 1.10: long names, and permissions, so the programs for UNIX, Linux, BSD, Mac OS X, NeXTSTEP, BeOS,
  Haiku and the Amiga are executable.
- Joliet: long names for Windows.
- Apple ISO 9660 extensions: type, creator and Finder flags, and resource forks recorded as associated files.
- Amiga: protection bits, the executable ones for the Amiga programs, and a comment.
- Acorn (ARCHIMEDES): RISC OS file types. This area comes first in every System Use Area, and the SUSP "SP" entry
  tells to skip it, so the other extensions follow it.

## RISC OS floppy

    ./mkadfsd.py ../diskimgs/riscos.adf FSSETTER ../projects/make/riscos/fssetter,ff8 ReadMe,fff

Creates an 800 KiB ADFS D floppy image with the files given in its root directory. The file type is taken from
the `,xxx` suffix of each file, so copy `roreadme.txt` as `ReadMe,fff` first.
