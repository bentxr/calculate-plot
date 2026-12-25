# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([1, 2, 5], [1, 3, 2])
axs[0, 1].plot([1, 2, 5], [1, 3, 2])
axs[0, 2].plot([1, 2, 5], [1, 3, 2])
axs[1, 0].plot([1, 2, 5], [1, 3, 2])
axs[1, 1].plot([1, 2, 5], [1, 3, 2])
axs[1, 2].plot([1, 2, 5], [1, 3, 2])
axs[0, 0].set(title='gone', xlabel='gone', facecolor='0.9', xscale='log', yinverted=True, axisbelow=True, aspect=3)
axs[0, 0].tick_params(length=9, labeltop=True)
axs[0, 0].margins(0.3)
axs[0, 0].plot([1, 2], [1, 1], label='a')
axs[0, 0].legend()
axs[0, 0].grid(True)
axs[0, 0].set_axis_off()
axs[0, 0].clear()
axs[0, 1].set_prop_cycle(color=['r', 'g'])
axs[0, 1].set_xticks([1, 4])
axs[0, 1].cla()
axs[0, 1].plot([1, 2, 5], [10, 30, 20])
axs[0, 1].set_xlabel('new')
axs[1, 0].sharex(axs[0, 2])
axs[1, 0].set_xscale('log')
axs[1, 0].clear()
axs[1, 0].plot([1, 2, 5], [4, 5, 6])
t = axs[1, 1].twinx()
t.plot([1, 2], [8, 9])
t.clear()
t.plot([1, 5], [70, 90], color='r')
plt.sca(axs[1, 2])
plt.cla()
axs[1, 2].loglog([3, 50], [2, 700])

if __name__ == "__main__":
    plt.show()
