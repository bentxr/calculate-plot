# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3), sharey=True, layout='constrained')
axs[0].plot([1, 2, 5], [1, 300, 20])
axs[1].plot([1, 2, 5], [1, 300, 20])
axs[2].plot([1, 2, 5], [1, 300, 20])
axs[2].set_yscale('log', base=2)
axs[2].remove()
axs[0].remove()
axs[1].grid(True)

if __name__ == "__main__":
    plt.show()
