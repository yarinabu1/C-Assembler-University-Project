CC          = gcc
CFLAGS      = -ansi -Wall -pedantic -g 
LDFLAGS     = 
PROG_NAME   = assembler
BUILD_DIR   = build
OBJ_DIR     = $(BUILD_DIR)/obj
BIN_DIR     = $(BUILD_DIR)/bin
OUTPUT_DIR  = output
ZIP_NAME    = assembler_project.zip

# Source and header files
SRC_FILES = main.c parser.c absTreeList.c symbolTable.c translationUnit.c globals.c macroParser.c initialize.c
HDR_FILES = parser.h absTreeList.h symbolTable.h defines.h translationUnit.h globals.h macroParser.h initialize.h main.h
OBJ_FILES = $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(SRC_FILES)))

ifdef DEBUG
    CFLAGS += -g
endif

.PHONY: clean build_env all zip run

# Target to build the final executable
all: build_env $(BIN_DIR)/$(PROG_NAME)

$(BIN_DIR)/$(PROG_NAME): $(OBJ_FILES)
	$(CC) $(CFLAGS) $(OBJ_FILES) -o $@

# Rule to compile each .c file into .o
$(OBJ_DIR)/%.o: %.c $(HDR_FILES)
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to create the build directory and the output directory in the main project directory
build_env:
	mkdir -p $(BUILD_DIR) $(OBJ_DIR) $(BIN_DIR) $(OUTPUT_DIR)

# Rule to clean the build
clean:
	rm -rf $(BUILD_DIR)
	rm -f *.am *.ob *.ent *.ext

# Rule to create a zip file of the project
zip: clean
	rm -f $(ZIP_NAME)
	zip -r $(ZIP_NAME) *

# Rule to run the program with an input file
run: all
	./$(BIN_DIR)/$(PROG_NAME)