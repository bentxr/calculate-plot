# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
axs[0].plot([1, 2, 5], [1, 3, 2])
fig.supxlabel('moved', x=0.2, y=0.05, ha='left', color='g', fontsize=15)
fig.supylabel('flat', rotation='horizontal', weight='bold')
fig.supxlabel('again')

if __name__ == "__main__":
    plt.show()
