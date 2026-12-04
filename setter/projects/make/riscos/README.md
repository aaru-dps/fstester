This directory contains the Makefile for 26-bit Acorn RISC OS 3.1 and later, using the SharedCLibrary in ROM.

The cross compiler is GCCSDK 3.4.6 as patched by [gcc-apcs26](https://github.com/acorn-playground/gcc-apcs26),
built inside a Docker container together with 26-bit versions of the SharedCLibrary stubs and libgcc.

Run `./build.sh` to create the Docker image (first time only, takes a few minutes) and build `fssetter,ff8`.
`./build.sh --rebuild` recreates the image, `./build.sh clean` removes the build output.

On RISC OS run it as `fssetter ADFS::0.$`, or with any other path where the tests should be created.
The log is written to `fssetlog` in the current directory.
