# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
with plt.rc_context({'lines.linewidth': 5, 'patch.facecolor': 'g'}):
    axs[0].plot([1, 2])
    with plt.rc_context(rc={'lines.color': 'r', 'lines.linewidth': 1}):
        axs[0].plot([2, 1])
        plt.rc(('xtick', 'ytick'), color='b')
        axs[0].axhline(1.5)
    axs[0].plot([1.5, 1.7])
axs[1].plot([1, 2])
with plt.rc_context():
    plt.rc('text', color='r')
    axs[1].text(0.2, 1.5, 'red')
axs[1].text(0.6, 1.2, 'black')

if __name__ == "__main__":
    plt.show()
