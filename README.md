# DCT Image Compressor

A JPEG-inspired image compression system implemented from scratch in C++. The project covers the full encode-decode pipeline including 2D DCT, quantization, zigzag scanning, and run-length encoding, along with rate-distortion analysis.

## Dependencies

**C++ build**
- `g++` or `clang++` with C++17 support
- `make`

**Image conversion**
- `ffmpeg` — to convert input images to PGM format

**Python plot**
- Python 3
- `matplotlib` — `pip3 install matplotlib`

**macOS**
```bash
brew install ffmpeg
pip3 install matplotlib
```

**Ubuntu/Debian**
```bash
sudo apt install g++ make ffmpeg python3 python3-pip
pip3 install matplotlib
```

## Pipeline

### Encoder (`main.cpp`)
1. **Load image** — reads a grayscale PGM file into a flat pixel buffer
2. **Block splitting** — divides the image into 8×8 pixel blocks
3. **Level shift** — subtracts 128 from each pixel to center values around zero
4. **2D DCT** — applies a separable 1D DCT first to rows, then to columns of each block, converting spatial data to frequency coefficients
5. **Quantization** — divides each coefficient by a value from the JPEG standard luminance quantization table, rounding to integers. A scale factor controls compression aggressiveness
6. **Zigzag scan** — reorders the 8×8 matrix into a 1D vector following a zigzag pattern, grouping low-frequency coefficients first
7. **Run-length encoding (RLE)** — encodes runs of zero AC coefficients as (run, value) pairs, terminated by an EOB marker
8. **Binary output** — writes image dimensions and all RLE symbols to `compressed.bin`

### Decoder (`decoder.cpp`)
1. **Read binary file** — loads image dimensions and RLE symbols
2. **RLE decode** — expands (run, value) pairs back into 64-element zigzag vectors per block
3. **Inverse zigzag** — places values back into an 8×8 matrix
4. **Dequantization** — multiplies each coefficient by the corresponding quantization table value
5. **2D IDCT** — applies inverse DCT to reconstruct spatial pixel values
6. **Shift + clamp** — adds 128 and clips values to the 0–255 range
7. **PGM output** — reconstructs the full image and writes it to a PGM file

## Rate-Distortion Analysis

The encoder is run at five quantization scales (0.25, 0.5, 1.0, 2.0, 4.0), where a lower scale means finer quantization (higher quality, more bits). For each scale, PSNR is measured between the original and reconstructed image.

| Scale | Bits per pixel | PSNR (dB) |
|-------|---------------|-----------|
| 0.25  | 11.13         | 49.26     |
| 0.5   | 10.58         | 43.63     |
| 1.0   | 5.89          | 39.52     |
| 2.0   | 4.33          | 36.68     |
| 4.0   | 3.18          | 33.67     |

![Rate-Distortion Curve](rd_curve.png)

## Build & Run

```bash
make
./main <input.pgm>
```

This encodes the input image at all quality levels, writes `compressed.bin` and per-scale PGM outputs, and saves `rd_data.csv`.

To regenerate the R-D curve plot:

```bash
python3 plot_rd.py
```

## Input preparation

Convert a JPEG to grayscale PGM using ffmpeg:

```bash
ffmpeg -i image.jpg image.pgm
```

## Potential next steps

- **Huffman entropy coding** — replace raw integer storage of RLE symbols with Huffman coding. Frequent small values would be encoded with fewer bits, significantly reducing file size and bringing the rate-distortion curve closer to standard JPEG performance
- **Color image support** — extend the pipeline to handle YCbCr color images with 4:2:0 chroma subsampling\
- **Intra prediction** — predict each block from neighboring reconstructed pixels before applying the DCT, reducing the energy in the residual and improving compression efficiency
- **DC differential coding** — encode DC coefficients as the difference from the previous block's DC value rather than absolute values, as done in real JPEG

## File overview

| File | Description |
|------|-------------|
| `main.cpp` | Encoder + entry point |
| `decoder.cpp` | Decoder |
| `PSNR.cpp` | PSNR metric |
| `dctConverter.hpp` | Shared types, quantization table, zigzag tables, function declarations |
| `plot_rd.py` | Plots rate-distortion curve from `rd_data.csv` |
| `Makefile` | Build configuration |
