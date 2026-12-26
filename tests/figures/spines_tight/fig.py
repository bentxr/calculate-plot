# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 2.6), layout='constrained')
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0].spines.left.set_position(('outward', 20))
axs[0].spines.bottom.set_position(('axes', -0.2))
axs[0].set_xlabel('label')
axs[1].set_ylabel('long\nlabel')
axs[1].spines.left.set_position(('axes', 1.1))

if __name__ == "__main__":
    plt.show()
