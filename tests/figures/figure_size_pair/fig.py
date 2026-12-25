# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(6, 3))
axs.plot([1, 2, 5], [1, 3, 2])
fig.set_size_inches((4, 4))
fig.set_figwidth(5)
fig.set_figheight(2.5)
fig.set_facecolor('0.9')
fig.set_edgecolor('r')
fig.set_linewidth(6)

if __name__ == "__main__":
    plt.show()
