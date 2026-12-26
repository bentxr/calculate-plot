# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0].set_xlabel('abscissa')
axs[0].set_ylabel('ordinate')
axs[1].set_xlabel('abscissa')
axs[1].set_ylabel('ordinate')
axs[2].set_xlabel('abscissa')
axs[2].set_ylabel('ordinate')
axs[0].xaxis.set_label_coords(0.9, -0.05)
axs[0].yaxis.set_label_coords(-0.05, 1.02)
axs[1].xaxis.set_label_coords(2.5, 1, transform=axs[1].transData)
axs[1].yaxis.set_label_coords(0.36, 0.5, fig.transFigure)
axs[2].yaxis.set_label_coords(x=1.05, y=0.3)
axs[2].yaxis.set_label_position('right')
axs[2].xaxis.set_label_text('other', color='r', fontsize=13)

if __name__ == "__main__":
    plt.show()
