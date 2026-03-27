#pragma once

#include <cmath>
#include <vector>
#include <iostream>
#include <fstream>

// JPEG standard luminance quantization table (ISO/IEC 10918-1, quality 50)
const int Q[8][8] = {
    { 16, 11, 10, 16,  24,  40,  51,  61 },
    { 12, 12, 14, 19,  26,  58,  60,  55 },
    { 14, 13, 16, 24,  40,  57,  69,  56 },
    { 14, 17, 22, 29,  51,  87,  80,  62 },
    { 18, 22, 37, 56,  68, 109, 103,  77 },
    { 24, 35, 55, 64,  81, 104, 113,  92 },
    { 49, 64, 78, 87, 103, 121, 120, 101 },
    { 72, 92, 95, 98, 112, 100, 103,  99 }
};


// Zig-zag scan order: maps output index 0..63 to (row, col) in the 8x8 block
static const int ZZ_ROW[64] = {
    0,0,1,2,1,0,0,1,2,3,4,3,2,1,0,0,
    1,2,3,4,5,6,5,4,3,2,1,0,0,1,2,3,
    4,5,6,7,7,6,5,4,3,2,1,2,3,4,5,6,
    7,7,6,5,4,3,4,5,6,7,7,6,5,6,7,7
};
static const int ZZ_COL[64] = {
    0,1,0,0,1,2,3,2,1,0,0,1,2,3,4,5,
    4,3,2,1,0,0,1,2,3,4,5,6,7,6,5,4,
    3,2,1,0,1,2,3,4,5,6,7,7,6,5,4,3,
    2,3,4,5,6,7,7,6,5,4,5,6,7,7,6,7
};

struct RLESymbol {                                                                       
      int run;                                                                             
      int value;                         
};  

double decodeDCT(std::vector<uint8_t> &original, float scale, std::string outFile);
double computePSNR(std::vector<uint8_t>&, std::vector<uint8_t>&);  