# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(9, 8))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].set_xlim(0, 1)
axs[0, 0].autoscale()
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
axs[0, 1].autoscale(False)
axs[0, 1].plot([5], [9], 's')
axs[0, 2].plot([0, 1, 2], [1, 3, 2])
axs[0, 2].autoscale(axis='x', tight=True)
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].set_xlim(-5, 5)
axs[1, 0].set_ylim(-5, 5)
axs[1, 0].autoscale(None)
axs[1, 0].set_autoscalex_on(True)
axs[1, 0].autoscale_view()
axs[1, 1].plot([0, 1, 2], [1, 3, 2])
axs[1, 1].set_autoscaley_on(False)
axs[1, 1].plot([5], [9], 's')
axs[1, 1].autoscale_view(tight=True, scalex=True, scaley=False)
axs[1, 2].plot([0, 1, 2], [1, 3, 2])
axs[1, 2].set_autoscale_on(False)
axs[1, 2].plot([5], [9], 's')
axs[1, 2].set_autoscale_on(True)
axs[1, 2].autoscale_view(scalex=False)
axs[2, 0].bxp([{'med': 2, 'q1': 1, 'q3': 3, 'whislo': 0, 'whishi': 4}], showfliers=False, patch_artist=True)
axs[2, 0].relim()
axs[2, 0].autoscale_view()
axs[2, 1].scatter([1, 2, 3], [3, 1, 2])
axs[2, 1].axhline(5)
axs[2, 1].axvspan(2, 6)
axs[2, 1].fill_between([0, 1], [0, 1])
axs[2, 1].relim()
axs[2, 1].autoscale()
axs[2, 2].bar([1, 2, 3], [3, 1, 2])
axs[2, 2].hlines([4], 0, 7)
axs[2, 2].pcolormesh([[1, 2], [3, 4]])
axs[2, 2].relim(visible_only=True)
axs[2, 2].autoscale_view()
plt.autoscale(axis='y', tight=False)

if __name__ == "__main__":
    plt.show()
