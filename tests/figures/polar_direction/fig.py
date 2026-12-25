# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6), subplot_kw={'projection': 'polar'})
axs[0, 0].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[0, 1].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[0, 2].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[1, 0].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[1, 1].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[1, 2].plot([0, 1, 2, 4], [1, 3, 2, 4])
axs[0, 0].invert_xaxis()
axs[0, 1].invert_yaxis()
axs[0, 2].set_ybound(1, 3)
axs[1, 0].set_xbound(0, 3)
axs[1, 1].set_ylim(0, 9)
axs[1, 1].autoscale()
axs[1, 2].axvline(2)
axs[1, 2].relim()
axs[1, 2].autoscale_view()

if __name__ == "__main__":
    plt.show()
