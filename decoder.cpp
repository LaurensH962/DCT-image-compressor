#include "dctConverter.hpp"


void runLengthDeccoder(std::vector<RLESymbol> &blockRle, std::vector<int> &zz){
    for (size_t i = 0; i < blockRle.size(); i++){        if (blockRle[i].run == -1 && blockRle[i].value == -1) break; // EOB
        if (blockRle[i].run == 0) {
            zz.push_back(blockRle[i].value);
        } else {
            for (int r = 0; r < blockRle[i].run; r++){
                zz.push_back(0);
            }
            zz.push_back(blockRle[i].value);
        }
    }
    while ((int)zz.size() < 64) zz.push_back(0); // pad remaining with zeros
}

void deQuantize(float (&X)[8][8], float scale){
    for (int r = 0; r < 8; r++){
        for (int c = 0; c < 8; c++){
            X[r][c] = X[r][c] * (Q[r][c] * scale);
        }
    }
}

void idct1d(float (&X)[8], float (&x)[8]) {
    const double PI = M_PI;
    for (int n = 0; n < 8; n++) {
        double sum = 0.0;
        for (int k = 0; k < 8; k++) {
            double alpha = (k == 0) ? 1.0 / sqrt(8.0) : 0.5;
            sum += alpha * X[k] * cos((2.0 * n + 1.0) * k * PI / 16.0);
        }
        x[n] = (float)sum;
    }
}

void idct2d(float (&X)[8][8], float (&x)[8][8]) {
    for (int i= 0; i < 8; i++){
        idct1d(X[i], x[i]);
    }
    for (int c = 0; c < 8; c++) {                                                            
        float col[8]; //copy original column                                                                       
        for (int r = 0; r < 8; r++){ 
            col[r] = x[r][c];
        }
        float Col[8]; //write into after dct                                                                       
        idct1d(col, Col);                   
        for (int r = 0; r < 8; r++) {
            x[r][c] = Col[r]; 
        }
  }  

}

double decodeDCT(std::vector<uint8_t> &original, float scale, std::string outFile){
    std::ifstream binFile("compressed.bin", std::ios::binary);                               
    int width, height;                                                                       
    binFile.read(reinterpret_cast<char*>(&width),  sizeof(int));                             
    binFile.read(reinterpret_cast<char*>(&height), sizeof(int));
    std::vector<RLESymbol> allRLE;                                                           
    RLESymbol sym;                                                                           
    while (binFile.read(reinterpret_cast<char*>(&sym.run),   sizeof(int)) &&                 
            binFile.read(reinterpret_cast<char*>(&sym.value), sizeof(int))) {                 
        allRLE.push_back(sym);                                                               
    }


    std::vector<uint8_t> outputPixels(width * height);
    int blockIndex = 0;                                                                      
    size_t i = 0;                                                                               
                                                                                            
    while (i < allRLE.size()) {                                                              
        // collect one block's worth of symbols until EOB                                    
        std::vector<RLESymbol> blockRLE;                                                     
        while (i < allRLE.size()) {                                                          
            blockRLE.push_back(allRLE[i]);
            if (allRLE[i].run == -1 && allRLE[i].value == -1) {
                i++; 
                break;
            }                  
            i++;                                                                             
        }
                                                                                            
        //  RLE decode → expand to 64 ints                            
        std::vector<int> zz;
        runLengthDeccoder(blockRLE, zz);
                                                                                            
        // inverse zigzag → fill float X[8][8]
        float X[8][8] = {};                  
        for (int i = 0; i < 64; i++)
             X[ZZ_ROW[i]][ZZ_COL[i]] = zz[i];                                                
                                                                                            
        deQuantize(X, scale);
                                                                                            
        // IDCT → float x[8][8]
        float x[8][8] = {};
        idct2d(X, x);
                                                                                            
        

        int blockRow = (blockIndex / (width / 8)) * 8;                                       
        int blockCol = (blockIndex % (width / 8)) * 8;     

        // shift + clamp, write into outputPixels at correct block position 
        for (int r = 0; r < 8; r++){
            for (int c = 0; c < 8; c++){
                int val = (int)x[r][c] + 128;
                if (val < 0)
                    val = 0;
                if (val > 255)
                    val = 255;
                outputPixels[(blockRow + r) * width + (blockCol + c)] = (uint8_t) val;
            }
        }                                  
        blockIndex++;
    }   
    std::ofstream pgm(outFile, std::ios::binary);
    pgm << "P5\n" << width << " " << height << "\n255\n";
    pgm.write(reinterpret_cast<char*>(outputPixels.data()), outputPixels.size());

    return computePSNR(original, outputPixels);
}