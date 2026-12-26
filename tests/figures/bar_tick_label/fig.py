# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].bar([1, 2, 3], [3, 1, 2], tick_label=['a', 'b', 'c'])
axs[0, 1].bar([1, 2.5], [3, 1], tick_label='same', align='edge', yerr=0.2)
axs[1, 0].barh([1, 2, 3], [3, 1, 2], tick_label=['a', 'b', 'c'], height=0.4)
axs[1, 1].barh(3, 2, tick_label='one')

if __name__ == "__main__":
    plt.show()
