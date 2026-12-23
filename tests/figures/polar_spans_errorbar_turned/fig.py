# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(7.0, 3.5))
ax1 = fig.add_subplot(121, projection='polar')
ax1.axvspan(0.2, 0.3)
ax1.axhspan(0.8, 0.9, 0.1, 0.4)
ax2 = fig.add_subplot(122, projection='polar')
ax2.errorbar([0.0, 1.0, 2.5, 4.0], [0.5, 1.0, 1.25, 0.75], xerr=0.2, yerr=0.1, capsize=5, fmt='o')
ax2.set_theta_zero_location('N')
ax2.set_theta_direction(-1)

if __name__ == "__main__":
    plt.show()
