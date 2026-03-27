#include "dctConverter.hpp"

double computePSNR(std::vector<uint8_t> &original, std::vector<uint8_t> &reconstructed) {
    double mse = 0.0;
    for (size_t i = 0; i < original.size(); i++) {
        double diff = original[i] - reconstructed[i];
        mse += diff * diff;
    }
    mse /= original.size();
    return 10.0 * log10((255.0 * 255.0) / mse);
}