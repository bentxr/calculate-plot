# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(6, 4), layout='constrained')
axs = fig.subplots(1, 2)
axs[0].plot([1, 3, 2])
axs[0].set_ylabel('a label')
fig.draw_without_rendering()
axs[1].set_title('later')
axs[1].plot([10000, 20000])

if __name__ == "__main__":
    plt.show()
