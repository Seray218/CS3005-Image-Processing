CC = cc
FLAGS = -std=c11 -Wall -Wextra -Wpedantic -Iinclude
ifeq ($(OS),Windows_NT)
EXE = .exe
endif
TESTS = test_image$(EXE) test_filters$(EXE) test_edges$(EXE) test_lbp$(EXE) test_noise$(EXE) test_metrics$(EXE)

.PHONY: all test clean
all: image.o filters.o edges.o lbp.o noise.o metrics.o

noise.o: src/noise.c include/noise.h include/image.h
metrics.o: src/metrics.c include/metrics.h include/image.h
lbp.o: src/lbp.c include/lbp.h include/image.h
image.o: src/image.c include/image.h
edges.o: src/edges.c include/edges.h include/image.h include/filters.h src/canny_internal.h
filters.o: src/filters.c include/filters.h include/image.h

%.o: src/%.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) -c $< -o $@

test_image$(EXE): tests/test_image.c image.o include/image.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o $(LDFLAGS) -o $@

test_filters$(EXE): tests/test_filters.c image.o filters.o include/image.h include/filters.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o filters.o $(LDFLAGS) -lm -o $@

test_edges$(EXE): tests/test_edges.c image.o edges.o filters.o include/image.h include/edges.h src/canny_internal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o edges.o filters.o $(LDFLAGS) -lm -o $@

test_lbp$(EXE): tests/test_lbp.c image.o lbp.o include/image.h include/lbp.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o lbp.o $(LDFLAGS) -lm -o $@

test_noise$(EXE): tests/test_noise.c image.o noise.o include/image.h include/noise.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o noise.o $(LDFLAGS) -lm -o $@

test_metrics$(EXE): tests/test_metrics.c image.o filters.o metrics.o include/image.h include/metrics.h include/filters.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FLAGS) $< image.o filters.o metrics.o $(LDFLAGS) -lm -o $@

test: $(TESTS)
	./test_image$(EXE)
	./test_filters$(EXE)
	./test_edges$(EXE)
	./test_lbp$(EXE)
	./test_noise$(EXE)
	./test_metrics$(EXE)

clean:
	$(RM) image.o filters.o edges.o lbp.o noise.o metrics.o $(TESTS)
