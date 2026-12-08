This folder contains the source code for Mac OS.

The target is given as a Mac OS path to the volume to test, for example `Macintosh HD:`. The trailing
colon is optional, so `Macintosh HD` works as well. Do not start it with a colon: a leading colon makes
it a relative path, a folder inside the current one, and that one's volume is used instead.

Only the volume in the path is used: the tests always create their folders at the root of that volume.

Volume names can be typed with their spaces in the CodeWarrior arguments dialog, they are joined back
into a single path.
