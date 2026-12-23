# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7.0, 3.0))
axs[0].set_yscale('log')
axs[0].streamplot([0.0, 1.0, 2.0, 3.0], [0.0, 0.5, 1.0], np.array([[1.0, 1.0, 0.5, 1.0], [1.0, -0.3, 1.0, 1.0], [0.5, 1.0, 1.0, -1.0]], dtype=np.float64), np.array([[-1.0, 0.5, -0.2, 0.3], [0.4, -0.6, 1.0, 0.2], [-1.0, 0.6, 0.8, 0.1]], dtype=np.float64))
axs[1].specgram([0.1, 0.9, -0.4, 0.3, 1.2, -0.7, 0.2, 0.5, -1.1, 0.6, 0.8, -0.2, 0.4, 1.0, -0.9, 0.7], NFFT=8, noverlap=4)
r = plt.Polygon([[9, 2], [12, 2], [12, 3]])
axs[1].add_patch(r)

if __name__ == "__main__":
    plt.show()
