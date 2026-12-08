Aaru Filesystem Tester (Setter) for Acorn RISC OS
=================================================

fssetter creates files and directories that exercise the features of a
filing system, so an image of that disc can later be checked by Aaru.
This build is for 26-bit RISC OS 3.1 and later, and only needs the
SharedCLibrary in ROM.

Usage
-----

  *fssetter [-l] [-q] <path>

  -l  also write a log, called fssetlog, in the current directory
  -q  quiet, do not print to the screen

<path> is the directory where the tests are created. It must exist, and
it should be on an empty disc (or an empty directory) as many files and
directories are created there.

For example, to test the disc in floppy drive 0:

  *fssetter ADFS::0.$

Paths on RISC OS
----------------

A full path names the filing system, the disc, and the directories:

  FilingSystem::Disc.$.Directory.Directory

  ADFS         the filing system, followed by two colons
  0            the disc: a drive number, or the disc name
  $            the root directory of that disc
  .            separates the directories, from the root down

Examples:

  ADFS::0.$                 root of the floppy disc in drive 0
  ADFS::4.$                 root of the first hard disc
  ADFS::HardDisc4.$.Tests   directory Tests on the disc named HardDisc4
  SCSI::0.$                 root of the first SCSI disc
  RAM::RamDisc0.$           root of the RAM disc
  IDEFS::IDEDisc4.$         root of an IDE disc (IDEFS cards)

With ADFS, drives 0 to 3 are floppy discs and 4 to 7 are hard discs.
Using the disc name instead of the drive number finds the disc in
whatever drive it is.

Some other special characters:

  @   the current directory
  ^   the parent directory
  &   the user root directory
  %   the library directory

A path without a filing system and disc is taken from the current
directory, so these test the current directory or a directory in it:

  *fssetter @
  *fssetter Tests

To see where you are, and to change the current directory:

  *Dir ADFS::0.$
  *Cat

Names in a path are not case sensitive. On ADFS discs they are up to 10
characters long, and a "/" in a name is shown as "." by other systems
(so "file/txt" becomes "file.txt").

The tests always go in the directory given, whatever filing system it
is on, and the volume information is read from the disc that holds it.
