CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -O3
rayfold: main.cpp scene.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o $@
tests: tests.cpp scene.hpp
	$(CXX) $(CXXFLAGS) tests.cpp -o $@
.PHONY: test
test: tests rayfold
	./tests
	./rayfold 64 > tiny.ppm
	test "$$(wc -c < tiny.ppm)" = 6157
	! ./rayfold 0 > /dev/null
