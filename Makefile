CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -O3
HEADERS = geometry.hpp bvh.hpp scene.hpp render.hpp
rayfold: main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp -pthread -o $@
tests: tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) tests.cpp -pthread -o $@
.PHONY: test demo clean
test: tests rayfold
	./tests
	python3 tools/check.py
demo: rayfold
	python3 tools/knot.py > scenes/knot.obj
	./rayfold 960 --scene scenes/bronze.rf --samples 48 --jobs 2 > bronze.ppm
	python3 tools/to_png.py bronze.ppm bronze.png
clean:
	rm -f tests rayfold
