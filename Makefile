#
# Makefile for cordlab (CS:APP Cord Lab)
#
# Directory layout:
#   code/  - Core solution (cord.c, cord-interface.h)
#   test/  - Student tests (test-cord.c)
#   util/  - Utilities     (xalloc.h)
#
# Pre-compiled grading .o files remain in the project root.
#

CC = gcc
CFLAGS = -std=c11 -g -Og -Wall -Wextra -Wpedantic -Wconversion
CFLAGS += -Wstrict-prototypes -Wmissing-prototypes -Wwrite-strings
CFLAGS += -Wno-unused-parameter
INCLUDES = -Icode -Iutil

LDFLAGS = -no-pie

# Object files we compile
CORD_OBJ = code/cord.o
TEST_OBJ = test/test-cord.o

# Pre-compiled grading object files (source not provided)
GRADE_OBJS = grade-iscord.o grade-basic.o grade-rec.o grade-sub.o makesomecords.o

PROGRAMS = test-cord grade-iscord grade-basic grade-rec grade-sub

.PHONY: all
all: $(PROGRAMS)

# Compile object files
code/cord.o: code/cord.c code/cord-interface.h util/xalloc.h
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ -c $<

test/test-cord.o: test/test-cord.c code/cord-interface.h util/xalloc.h
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ -c $<

# Linking rules
test-cord: $(CORD_OBJ) $(TEST_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

grade-iscord: grade-iscord.o $(CORD_OBJ) makesomecords.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

grade-basic: grade-basic.o $(CORD_OBJ) makesomecords.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

grade-rec: grade-rec.o $(CORD_OBJ) makesomecords.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

grade-sub: grade-sub.o $(CORD_OBJ) makesomecords.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

# Run all grading tests
.PHONY: test
test: all
	./grade-cordlab

# Run only the student test
.PHONY: test-student
test-student: test-cord
	./test-cord

.PHONY: clean
clean:
	rm -f $(CORD_OBJ) $(TEST_OBJ) $(PROGRAMS)
