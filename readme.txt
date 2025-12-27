Assembler Project - README

Build:
------
Run:
    make

The assembler will be built at:
    build/bin/assembler

Run:
----
Run the assembler with one or more files (**without .as extension**):

    ./build/bin/assembler <path_to_input_file1> <path_to_input_file2> ...

Examples:
    ./build/bin/assembler Testers/invalid_inputs/inst_error_tester/inst_error_tester
    ./build/bin/assembler Testers/valid_inputs/university_input/university_input

Each file will be processed as <path>.as (e.g., testers/input.as).

Output:
-------
For each input file, output files are created in the output/ directory:

- output/<filename>.ob   (machine code)
- output/<filename>.ent  (if entry labels exist)
- output/<filename>.ext  (if extern labels exist)

Notes:
------
- Make sure the output/ directory exists.
- The assembler does not create subfolders inside output/.
- The project uses ANSI C (ISO C90) standard.
