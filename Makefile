# Variables
COMPILER = g++
OPTIONS = -Wall -g -fopenmp
OPTIONS_RELEASE = -Wall -s -Ofast -march=native -fopenmp -flto=auto
LD_FLAGS = -fopenmp -flto=auto
PROGRAM = main.out
CPPFILES = driver.cpp libs/ppm_io.cpp
HPPFILES = geometry/* light/* libs/ppm_io.h

run: $(PROGRAM)
	./$(PROGRAM); display result.ppm

debug: $(CPPFILES) $(HPPFILES)
	$(COMPILER) $(OPTIONS) $(CPPFILES) -o $(PROGRAM) -fopenmp

release: $(CPPFILES) $(HPPFILES)
	$(COMPILER) $(OPTIONS_RELEASE) $(CPPFILES) -o $(PROGRAM) $(LD_FLAGS)

clean:
	rm -f *.out
