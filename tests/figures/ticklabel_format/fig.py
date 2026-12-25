# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(10, 8))
axs[0, 0].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[0, 1].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[0, 2].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[1, 0].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[1, 1].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[1, 2].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[2, 0].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[2, 1].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[2, 2].plot([0, 1000000.0, 2000000.0], [0.00010002, 0.0003, 0.0002])
axs[0, 0].ticklabel_format(style='plain')
axs[0, 1].ticklabel_format(style='SCI', scilimits=(0, 0), axis='Y')
axs[0, 2].ticklabel_format(useOffset=500000.0, axis='x')
axs[1, 0].ticklabel_format(useMathText=True)
axs[1, 1].ticklabel_format(scilimits=(3, 3), useOffset=False, useLocale=False)
axs[1, 2].set_xlim(1000000.0, 1000003.0)
axs[1, 2].ticklabel_format(useOffset=False, axis='x')
axs[2, 0].set_xlim(1000000.0, 1000003.0)
axs[2, 0].ticklabel_format(useMathText=True, axis='x')
axs[2, 0].ticklabel_format(axis='y', style='', scilimits=(-9, 9))
axs[2, 1].set_yscale('log')
axs[2, 1].ticklabel_format(axis='x', scilimits=(-2, 2))
axs[2, 1].ticklabel_format()
plt.ticklabel_format(style='plain', axis='both')

if __name__ == "__main__":
    plt.show()
