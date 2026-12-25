# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(10, 8))
axs[0, 0].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[0, 1].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[0, 2].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[1, 0].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[1, 1].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[1, 2].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[2, 0].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[2, 1].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[2, 2].plot([1, 10, 100], [0.2, 0.6, 0.4])
axs[0, 0].minorticks_on()
axs[0, 0].grid(True, which='both')
axs[0, 1].set_xscale('log')
axs[0, 1].minorticks_off()
axs[0, 2].set_xscale('log')
axs[0, 2].set_xticks([2, 20], minor=True)
axs[0, 2].minorticks_on()
axs[1, 0].set_xscale('symlog', linthresh=2)
axs[1, 0].set_yscale('logit')
axs[1, 0].minorticks_off()
axs[1, 1].set_xscale('symlog', linthresh=2, subs=[2, 5])
axs[1, 1].set_yscale('logit')
axs[1, 1].minorticks_off()
axs[1, 1].minorticks_on()
axs[1, 2].minorticks_off()
axs[1, 2].set_xscale('log')
axs[2, 0].set_xticks([0, 50, 100])
axs[2, 0].minorticks_on()
axs[2, 0].tick_params(which='minor', length=6, color='red')
axs[2, 1].set_yticks([0.25, 0.3], labels=['a', 'b'], minor=True)
axs[2, 1].minorticks_on()
plt.minorticks_on()
plt.minorticks_off()
plt.minorticks_on()

if __name__ == "__main__":
    plt.show()
