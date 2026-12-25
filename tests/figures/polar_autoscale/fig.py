# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3), subplot_kw={'projection': 'polar'})
axs[0].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[1].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[2].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[0].set_xticks([0, 1, 3])
axs[0].autoscale()
axs[1].set_yticks([1, 2, 4])
axs[1].autoscale()
axs[2].autoscale(axis='x', tight=True)

if __name__ == "__main__":
    plt.show()
