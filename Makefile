# Makefile — Параллельное размытие изображений (MPI)
# Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
# macOS: brew install open-mpi

MPICXX   ?= mpicxx
CXX      ?= c++
CXXFLAGS ?= -O3 -std=c++17 -Wall -Wextra

all: blur_mpi blur_seq compare_pgm

blur_mpi: blur_mpi.cpp pgm_io.hpp
	$(MPICXX) $(CXXFLAGS) -o $@ blur_mpi.cpp

blur_seq: blur_seq.cpp pgm_io.hpp
	$(CXX) $(CXXFLAGS) -o $@ blur_seq.cpp

compare_pgm: compare_pgm.cpp pgm_io.hpp
	$(CXX) $(CXXFLAGS) -o $@ compare_pgm.cpp

clean:
	rm -f blur_mpi blur_seq compare_pgm

.PHONY: all clean
