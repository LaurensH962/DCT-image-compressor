CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror

main: main.cpp decoder.cpp PSNR.cpp dctConverter.hpp
	$(CXX) $(CXXFLAGS) -o DCT_compressor main.cpp decoder.cpp PSNR.cpp

clean:
	rm -f main