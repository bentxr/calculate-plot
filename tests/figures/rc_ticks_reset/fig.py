# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
plt.rcParams.update({'xtick.color': 'r', 'ytick.labelsize': 15, 'grid.color': 'b'})
axs[0].tick_params(axis='x', reset=True)
axs[0].plot([1, 2])
axs[0].grid(True)
axs[1].plot([1, 2])
axs[1].cla()
axs[1].plot([2, 1])
axs[1].grid(True, color='c')

if __name__ == "__main__":
    plt.show()
