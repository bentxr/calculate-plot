# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(6, 5), sharex=True, sharey='row')
axs[0, 0].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[0, 1].plot([0, 1000000.0, 2000000.0], [1, 4, 2])
axs[1, 0].plot([0, 1000000.0, 2000000.0], [2, 3, 2])
axs[1, 1].plot([0, 1000000.0, 2000000.0], [2, 4, 2])
axs[0, 1].ticklabel_format(style='plain')
axs[0, 0].minorticks_on()
axs[1, 1].twinx()
axs[1, 1].set_xlabel('below')

if __name__ == "__main__":
    plt.show()
