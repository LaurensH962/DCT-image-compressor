// #include <cstdio>
#include "dctConverter.hpp"

// 1D DCT on 8 values.
//
// Formula: X[k] = alpha(k) * sum over n=0..7 of: x[n] * cos((2n+1) * k * PI / 16)
//
// alpha(0) = 1/sqrt(8)   <- normalizes the DC term
// alpha(k) = 1/2         <- for all other frequencies
//
// Input:  x[8]  - 8 spatial values
// Output: X[8]  - 8 frequency coefficients






void dct1d(float (&x)[8], float (&X)[8]) {
    const double PI = M_PI;
    for (int k = 0; k < 8; k++) {
        double alpha = (k == 0) ? 1.0 / sqrt(8.0) : 0.5;
        double sum = 0.0;
        for (int n = 0; n < 8; n++) {
            sum += x[n] * cos((2.0 * n + 1.0) * k * PI / 16.0);
        }
        X[k] = (float)(alpha * sum);
    }
}

void dct2d(float (&x)[8][8], float (&X)[8][8]) {
    for (int i= 0; i < 8; i++){
        dct1d(x[i], X[i]);
    }
    for (int c = 0; c < 8; c++) {                                                            
        float col[8]; //copy original column                                                                       
        for (int r = 0; r < 8; r++){ 
            col[r] = X[r][c];
        }
        float Col[8]; //write into after dct                                                                       
        dct1d(col, Col);                   
        for (int r = 0; r < 8; r++) {
            X[r][c] = Col[r]; 
        }
  }  

}

void shiftRange(float (&x)[8][8]){
    for (int r = 0; r < 8; r++){
        for (int c = 0; c < 8; c++){
            x[r][c] -= 128;
        }
    }
}


void quantize(float (&X)[8][8], float scale){
    for (int r = 0; r < 8; r++){
        for (int c = 0; c < 8; c++){
            X[r][c] = round(X[r][c] / (Q[r][c] * scale));
        }
    }
}

void runLengthEncoder(std::vector<RLESymbol> &rle, std::vector<int> &out){
    int run = 0;
    for (int i = 0; i < 64; i++) {
        if (out[i] == 0) {
            run++;
        } else {
            rle.push_back({run, out[i]});
            run = 0;
        }
    }
    rle.push_back({-1, -1}); // EOB
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./main <input.pgm>\n";
        return 1;
    }

    //load image
    std::ifstream file(argv[1], std::ios::binary);
    int width, height, maxval;
    std::string mdata;
    file >> mdata >> width >> height >> maxval;
    file.ignore();
    std::vector<uint8_t> pixels(width * height);
    file.read(reinterpret_cast<char*>(pixels.data()), pixels.size());



    std::ofstream rdCSV("rd_data.csv");
    rdCSV << "scale,bpp,psnr\n";

    std::vector<float> scales = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f};

    for (float scale : scales) {
        std::vector<RLESymbol> allRLE;

        for (int blockRow = 0; blockRow < height; blockRow += 8) {
            for (int blockCol = 0; blockCol < width; blockCol += 8) {

                float x[8][8] = {};
                for (int r = 0; r < 8; r++)
                    for (int c = 0; c < 8; c++)
                        x[r][c] = pixels[(blockRow + r) * width + (blockCol + c)];

                float X[8][8];
                shiftRange(x);
                dct2d(x, X);
                quantize(X, scale);

                std::vector<int> out;
                for (int i = 0; i < 64; i++)
                    out.push_back((int)X[ZZ_ROW[i]][ZZ_COL[i]]);

                std::vector<RLESymbol> rle;
                runLengthEncoder(rle, out);
                allRLE.insert(allRLE.end(), rle.begin(), rle.end());
            }
        }

        std::ofstream out("compressed.bin", std::ios::binary);
        out.write(reinterpret_cast<char*>(&width),  sizeof(int));
        out.write(reinterpret_cast<char*>(&height), sizeof(int));
        for (auto& sym : allRLE) {
            out.write(reinterpret_cast<char*>(&sym.run),   sizeof(int));
            out.write(reinterpret_cast<char*>(&sym.value), sizeof(int));
        }
        out.close();

        long fileSize = (long)allRLE.size() * 2 * sizeof(int) + 2 * sizeof(int);
        double bpp = (fileSize * 8.0) / (width * height);

        std::string outFile = "output_scale" + std::to_string(scale) + ".pgm";
        double psnr = decodeDCT(pixels, scale, outFile);

        std::cout << "scale=" << scale << "  bpp=" << bpp << "  PSNR=" << psnr << " dB\n";
        rdCSV << scale << "," << bpp << "," << psnr << "\n";
    }

    rdCSV.close();
    return 0;
}
