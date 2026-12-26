# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].plot([1, 2], label='a rather long label')
axs[0].scatter([0, 1], [2, 1], label='dots')
axs[0].errorbar([0, 1], [1, 1], yerr=0.2, label='bars')
axs[1].plot([1, 2], label='a rather long label')
axs[1].scatter([0, 1], [2, 1], label='dots')
axs[1].errorbar([0, 1], [1, 1], yerr=0.2, label='bars')
axs[0].legend(reverse=True, title='T', alignment='left', linewidth=3, draggable=False)
axs[1].legend(reverse=True, ncols=2, title='a title', alignment='right', linewidth=None)

if __name__ == "__main__":
    plt.show()
