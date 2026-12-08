This folder contains the source code for NetWare 3.12 and later, built as an NLM that uses CLIB.

Load it from the server console giving a NetWare path as target, for example:

    LOAD SYS:FSSETTER SYS:FSTEST

Some tests depend on the name spaces loaded on the target volume:

- Filenames are created in every loaded name space (DOS, LONG, MAC, NFS and NT).
- Resource forks need the Macintosh name space (ADD NAME SPACE MAC TO VOLUME ...).

Functions only present in NetWare 4 and later are resolved at run time, so the same NLM loads on NetWare 3.x.
