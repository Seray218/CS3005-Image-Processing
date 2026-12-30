CC = cc
FLAGS = -std=c11 -Wall -Wextra -Wpedantic -Iinclude
ifeq ($(OS),Windows_NT)
EXE = .exe
endif
CORE = image filters edges lbp noise metrics geometry intensity pgm session
OBJ = $(addsuffix .o,$(CORE))
HEADERS = $(wildcard include/*.h) src/canny_internal.h
TESTS = $(addprefix test_,$(addsuffix $(EXE),$(CORE)))
APP = cs3005$(EXE)

.PHONY: all test clean check-memory
all: $(APP)

%.o: src/%.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -c $< -o $@

$(APP): main.o menu.o $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -lm -o $@

$(TESTS): test_%$(EXE): tests/test_%.c $(OBJ) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -UNDEBUG $< $(OBJ) $(LDFLAGS) -lm -o $@

test_menu$(EXE): tests/test_menu.c menu.o $(OBJ) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -UNDEBUG $< menu.o $(OBJ) $(LDFLAGS) -lm -o $@

test: $(APP) $(TESTS) test_menu$(EXE)
	./test_image$(EXE)
	./test_filters$(EXE)
	./test_edges$(EXE)
	./test_lbp$(EXE)
	./test_noise$(EXE)
	./test_metrics$(EXE)
	./test_geometry$(EXE)
	./test_intensity$(EXE)
	./test_pgm$(EXE)
	./test_session$(EXE)
	./test_menu$(EXE)

check-memory:
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -UNDEBUG -include tests/track.h tests/memory.c $(addprefix src/,$(addsuffix .c,$(CORE))) $(LDFLAGS) -lm -o test_memory$(EXE)
	./test_memory$(EXE)

clean:
	$(RM) main.o menu.o $(OBJ) $(TESTS) $(APP) test_menu$(EXE) test_memory$(EXE)
