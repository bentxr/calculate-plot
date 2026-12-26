# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].errorbar([1.9277027862587655], [4.464411960837287], yerr=0.4)
a = mpatches.FancyArrowPatch((1.47, 2.67), (0.15, 2.78))
axs[0].add_patch(a)
axs[1].errorbar([1.9], [4.4], yerr=0.4, lolims=True)
b = mpatches.FancyArrowPatch((1.47, 2.67), (0.15, 2.78))
axs[1].add_patch(b)

if __name__ == "__main__":
    plt.show()
