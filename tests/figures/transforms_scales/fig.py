# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(9, 8))
t = mtransforms.Affine2D()
t.scale(10, 1)
axs[0, 0].set_xscale('log')
axs[0, 0].contourf([1, 10, 100], [1, 2, 3], [[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[0, 0].transData)
axs[0, 0].text(10, 2, 'turned', rotation=45, transform_rotates_text=True, transform=axs[0, 0].transData)
axs[0, 1].set_xscale('log')
axs[0, 1].pcolormesh([1, 10, 100, 1000], [1, 2, 3, 4], [[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[0, 1].transData)
axs[0, 1].scatter([2, 20], [2, 3], transform=t + axs[0, 1].transData)
b = axs[0, 1].get_xaxis_transform()
axs[0, 1].text(10, 0.5, 'blend', transform=b, rotation=30)
axs[1, 0].set_yscale('log')
axs[1, 0].bar([1, 2], [10, 100], transform=t + axs[1, 0].transData)
axs[1, 0].vlines([1, 2], 0.1, 0.5, transform=axs[1, 0].transAxes)
o = mtransforms.offset_copy(axs[1, 0].transData, fig, 5, 5, 'points')
axs[1, 0].plot([10, 20], [10, 100], 'o', transform=o)
p = plt.subplot(2, 2, 4, projection='polar')
p.plot([0, 1, 2], [1, 2, 3])
p.plot([0.2, 0.8], [0.5, 0.5], transform=p.transAxes)
px = p.get_xaxis_transform()
p.plot([1, 1], [0, 1], 'r', transform=px)
p.text(0.5, 0.5, 'mid', transform=p.transAxes)

if __name__ == "__main__":
    plt.show()
