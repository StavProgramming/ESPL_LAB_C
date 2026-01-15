# Compiler and Flags
CC = gcc
CFLAGS = -Wall -g
LDFLAGS = 

# Executable Names
SHELL_EXE = myshell
PIPE_EXE  = mypipeline
LOOP_EXE  = looper

# Object Files
SHELL_OBJS = myshell.o LineParser.o
PIPE_OBJS  = mypipeline.o
LOOP_OBJS  = looper.o

# --- Build Rules ---

# Default: Build everything required for Lab C
all: $(SHELL_EXE) $(PIPE_EXE) $(LOOP_EXE)

# Link the shell (requires LineParser)
$(SHELL_EXE): $(SHELL_OBJS)
	$(CC) $(CFLAGS) -o $(SHELL_EXE) $(SHELL_OBJS) $(LDFLAGS)

# Link the standalone pipeline
$(PIPE_EXE): $(PIPE_OBJS)
	$(CC) $(CFLAGS) -o $(PIPE_EXE) $(PIPE_OBJS) $(LDFLAGS)

# Link the signal looper
$(LOOP_EXE): $(LOOP_OBJS)
	$(CC) $(CFLAGS) -o $(LOOP_EXE) $(LOOP_OBJS) $(LDFLAGS)

# --- Compilation Rules (with Header Dependencies) ---

# myshell depends on its C file and the LineParser header
myshell.o: myshell.c LineParser.h
	$(CC) $(CFLAGS) -c myshell.c

# LineParser depends on its C file and its header
LineParser.o: LineParser.c LineParser.h
	$(CC) $(CFLAGS) -c LineParser.c

# mypipeline and looper are standalone (no LineParser needed)
mypipeline.o: mypipeline.c
	$(CC) $(CFLAGS) -c mypipeline.c

looper.o: looper.c
	$(CC) $(CFLAGS) -c looper.c

# --- Maintenance ---

.PHONY: clean all

# Remove all binaries and object files
clean:
	rm -f *.o $(SHELL_EXE) $(PIPE_EXE) $(LOOP_EXE)