# Build/run on macOS or Linux:  make run
CXX ?= clang++
CXXFLAGS ?= -std=c++17 -O2

internalSpac: internalSpac.cpp spacData.h platform.h
	$(CXX) $(CXXFLAGS) internalSpac.cpp -o $@

run: internalSpac
	./internalSpac

clean:
	rm -f internalSpac

.PHONY: run clean
