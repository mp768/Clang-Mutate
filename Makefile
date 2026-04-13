# A simple Makefile meant to build the 'clang-mutate' tool

# Set this to whatever path is necessary to invoke the 'llvm-config' command line tool 
# (for example, on linux it can be found somewhere in the '/usr/local' directory)
LLVM_CONFIG ?= llvm-config
 
TARGET = clang-mutate
SOURCES = mutate_tool.cpp

# We query the necessary build and linker flags directly from the `llvm-config` tool
CXXFLAGS += $(shell $(LLVM_CONFIG) --cxxflags)
LDFLAGS  += $(shell $(LLVM_CONFIG) --ldflags)

# Get the shared library that contains the code to analyze the AST with clang.
CLANG_LIBS = -lclang-cpp

# Query any additional libraries that are needed from LLVM to run this tool.
LLVM_LIBS = $(shell $(LLVM_CONFIG) --libs support core)

all: $(TARGET)

$(TARGET): $(SOURCES)
	clang++ $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(CLANG_LIBS) $(LLVM_LIBS)

clean:
	rm -f $(TARGET)
