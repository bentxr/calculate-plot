# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=0.4, uplims=True)
axs[0, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], yerr=[0.3, 0.4, 0.2, 0.5, 0.6, 0.3], lolims=True, capsize=3, fmt='o')
axs[0, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [8, 7, 9, 8.5, 10, 9], yerr=0.4, uplims=[True, False, True, False, True, False], lolims=[False, False, True, False, False, True], capsize=2, label='both')
axs[0, 0].legend()
axs[0, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], xerr=0.2, xuplims=True, fmt='s')
axs[0, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], xerr=[[0.3, 0.4, 0.2, 0.5, 0.6, 0.3], [0.5, 1, 1.5, 2, 2.5, 3]], yerr=0.3, xlolims=[True, False, True, False, True, False], lolims=True, capsize=4, ecolor='r')
axs[1, 0].invert_yaxis()
axs[1, 0].invert_xaxis()
axs[1, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], xerr=0.2, yerr=0.3, xuplims=True, lolims=True, uplims=[True, False, False, True, False, False])
axs[1, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=0.3, lolims=True, uplims=True, capsize=5)

if __name__ == "__main__":
    plt.show()
