QLI Tools

Feb 14, 2018

Copyright (C) 2017, 2018

This software is Licenced under the GPL v3. See LICENSE.TXT.

There are two components:
1. QLI and CSQ file preview and thumbnailer for Windows Explorer.

2. qlitool performs some management operations on QLI and CSQ 
   files. This is a console program and needs to be run from
   a command line.

qlitool has the following sub-commands:
  arrange
  clean_files
  to_svg

To get help on these commands, from a command line run:

  qlitool arrange --help
  qlitool clean_files --help
  qlitool to_svg --help

"arrange" will copy all qli files in the given files and folders 
into an "arrangement" directory. If files already exist in the
arrangement directory, they are not copied. Files are compared 
by file content (not file names). If two different files have 
the same file name, they are both copies, with one of the file
names suffixed with a '-vN'.

"clean_files" will rename any .qli files that are invalid (not 
readable by Creative Studio) to a different suffix so Creative 
Studio will not crash.

"to_svg" performs conversion from QLI and CSQ files to SVG 
(Scaleable Vector Graphics) format which allows the file to be 
viewed from web pages.





