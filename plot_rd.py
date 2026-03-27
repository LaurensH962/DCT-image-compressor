import matplotlib.pyplot as plt
import csv

bpp, psnr = [], []
with open("rd_data.csv") as f:
    reader = csv.DictReader(f)
    for row in reader:
        bpp.append(float(row["bpp"]))
        psnr.append(float(row["psnr"]))

plt.figure(figsize=(8, 5))
plt.plot(bpp, psnr, marker='o', linewidth=2, markersize=6)
plt.xlabel("Bits per pixel (bpp)")
plt.ylabel("PSNR (dB)")
plt.title("Rate-Distortion Curve — DCT Image Compression")
plt.grid(True)
plt.tight_layout()
plt.savefig("rd_curve.png", dpi=150)
plt.show()
print("Saved rd_curve.png")
