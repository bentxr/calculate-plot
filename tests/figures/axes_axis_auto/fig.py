# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6.0, 2.5))
axs[0].plot([0, 1, 2], [0, 5, 3])
axs[0].axis('equal')
axs[0].axis('auto')
axs[0].plot([3, 4], [6, 9])
axs[1].specgram([0.1, 0.9, -0.4, 0.3, 1.2, -0.7, 0.2, 0.5, -1.1, 0.6, 0.8, -0.2, 0.4, 1.0, -0.9, 0.7], NFFT=8, noverlap=4)
axs[1].plot([0, 6], [0, 2])

if __name__ == "__main__":
    plt.show()
