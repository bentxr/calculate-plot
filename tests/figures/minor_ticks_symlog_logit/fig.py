# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3)
axs[0, 0].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[0, 0].set_yscale('logit')
axs[0, 0].set_xscale('symlog', linthresh=2)
axs[0, 1].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[0, 1].set_yscale('logit')
axs[0, 1].set_xscale('symlog', linthresh=2)
axs[0, 2].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[0, 2].set_yscale('logit')
axs[0, 2].set_xscale('symlog', linthresh=1)
axs[1, 0].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[1, 0].set_yscale('logit')
axs[1, 0].set_xscale('symlog', linthresh=10)
axs[1, 1].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[1, 1].set_yscale('logit')
axs[1, 1].set_xscale('symlog', linthresh=2)
axs[1, 2].plot([-50, -3, 0, 2, 40, 300], [0.01, 0.2, 0.4, 0.6, 0.9, 0.99])
axs[1, 2].set_yscale('logit')
axs[1, 2].set_xscale('symlog', linthresh=2)
axs[0, 0].set_xticks([-20, -5, 5, 20, 200], minor=True)
axs[0, 0].set_yticks([0.05, 0.3, 0.7, 0.95], minor=True)
axs[0, 1].set_xticks([-30, 7, 30], ['a', 'b', 'c'], minor=True)
axs[0, 1].set_yticks([0.3, 0.95], ['p', 'q'], minor=True)
axs[0, 2].set_xticks([-1000, 3000], minor=True)
axs[0, 2].set_yticks([0.0005, 0.02, 0.03, 0.5], minor=True)
axs[1, 0].set_xticks([], minor=True)
axs[1, 0].set_yticks([], minor=True)
axs[1, 0].grid(True, which='both')
axs[1, 1].set_xticks([-10, 0, 10])
axs[1, 1].set_xticks([-5, 5], minor=True)
axs[1, 1].tick_params(which='minor', length=8, color='r')
axs[1, 2].set_yticks([0.15, 0.2, 0.25, 0.3, 0.8], minor=True)
axs[1, 2].set_ylim(0.1, 0.9)

if __name__ == "__main__":
    plt.show()
