Aaru Filesystem Tester (Setter)
===============================

fssetter creates files and directories that exercise the features of a
filesystem, so an image of that filesystem can later be checked by Aaru.

This disc contains:

  binaries   The compiled program, in a folder for each operating system,
             ready to copy and run.
  source     The source code, uncompressed, with the project files for
             every compiler.
  diskimgs   Floppy disk images with the program, for the systems that
             need it on a floppy.

The disc uses ISO 9660 with these extensions, so each system sees the
right names and file attributes:

  Rock Ridge   Long names and permissions for UNIX, Linux, BSD, Mac OS X,
               NeXTSTEP, BeOS and Haiku. The programs are executable.
  Joliet       Long names for Windows.
  Apple        Type and creator, and resource forks, for Mac OS.
  Amiga        Protection bits and comments for AmigaOS, MorphOS and AROS.
  Archimedes   File types for RISC OS.

Systems that see none of them get 8.3 names.

Run the program with the path where the tests should be created, for
example:

  fssetter A:\           MS-DOS, OS/2, Windows
  fssetter /mnt/test     UNIX and compatibles
  fssetter "Disk Name:"  Mac OS
  fssetter ADFS::0.$     RISC OS

Use a disk you do not need, as many files and directories are created.
See the README files next to each program for more details.

https://www.aaru.app
