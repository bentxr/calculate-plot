# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].plot([1, 2, 5], [1000, 30000, 2000])
axs[0, 1].plot([1, 2, 5], [1, 3, 2])
axs[1, 0].plot([1, 2, 5], [1, 3, 2])
axs[1, 1].plot([1, 2, 5], [0.001, 0.002, 0.0005])
axs[0, 0].set_xlabel('x of axs[0, 0]')
axs[0, 0].set_ylabel('y of axs[0, 0]')
axs[0, 0].set_title('axs[0, 0]')
axs[0, 1].set_xlabel('x of axs[0, 1]')
axs[0, 1].set_ylabel('y of axs[0, 1]')
axs[0, 1].set_title('axs[0, 1]')
axs[1, 0].set_xlabel('x of axs[1, 0]')
axs[1, 0].set_ylabel('y of axs[1, 0]')
axs[1, 0].set_title('axs[1, 0]')
axs[1, 1].set_xlabel('x of axs[1, 1]')
axs[1, 1].set_ylabel('y of axs[1, 1]')
axs[1, 1].set_title('axs[1, 1]')
axs[0, 0].tick_params(axis='x', rotation=55)
axs[0, 1].tick_params(top=True, labeltop=True)
fig.align_labels()
fig.align_titles()

if __name__ == "__main__":
    plt.show()
