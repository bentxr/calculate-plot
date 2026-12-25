# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[0, 0].set_xlabel('x')
axs[0, 0].set_ylabel('y')
axs[0, 1].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[0, 1].set_xlabel('x')
axs[0, 1].set_ylabel('y')
axs[0, 2].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[0, 2].set_xlabel('x')
axs[0, 2].set_ylabel('y')
axs[1, 0].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[1, 0].set_xlabel('x')
axs[1, 0].set_ylabel('y')
axs[1, 1].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[1, 1].set_xlabel('x')
axs[1, 1].set_ylabel('y')
axs[1, 2].plot([0, 1000000.0, 2000000.0], [1, 3, 2])
axs[1, 2].set_xlabel('x')
axs[1, 2].set_ylabel('y')
axs[0, 0].label_outer()
axs[0, 1].label_outer(remove_inner_ticks=True)
axs[1, 1].label_outer(True)
axs[1, 2].label_outer()
s = axs[0, 2].scatter([1, 2], [1, 2], c=[1, 2])
fig.colorbar(s, ax=axs[0, 2])
axs[0, 2].label_outer()

if __name__ == "__main__":
    plt.show()
