# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

p = mpath.Path([(0, 0), (1, 0), (1, 2), (0, 0)], [1, 2, 2, 79])
q = mpath.Path.unit_circle()
r = mpath.Path([(-1, -1), (0, 2), (1, -1)], [1, 3, 3])
u = mpath.Path([(0, 0), (3, 1), (-1, 2)])
fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].plot([1, 2, 3], marker=p, markersize=20, label='a path')
axs[0].plot([2, 3, 4], marker=q, markersize=14, mec='k')
axs[0].plot([3, 4, 5], marker=r, markersize=20, fillstyle='none')
axs[0].legend()
axs[1].scatter([1, 2, 3], [1, 2, 3], s=[100, 300, 500], marker=q, alpha=0.5)
axs[1].scatter([1, 2, 3], [2, 3, 4], s=300, marker=u)

if __name__ == "__main__":
    plt.show()
