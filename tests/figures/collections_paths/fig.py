# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
cu = mpath.Path([[0, 0], [1, 2], [2, 0]], [1, 3, 3])
tri = mpath.Path([[0, 0], [1, 0], [1, 1], [0, 0]])
mk = mpath.Path([[-3, -3], [3, -3], [0, 4], [-3, -3]])
p = mcoll.PathCollection([cu, tri], fc=['none', 'b'], ec='k')
axs[0].add_collection(p)
s1 = mcoll.PathCollection([mk], sizes=[1, 4, 9], fc='C2', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(s1)
s3 = mcoll.PathCollection([tri], transform=axs[1].transAxes, fc='C3', alpha=0.3)
axs[1].add_collection(s3)
s3.set_paths([cu])

if __name__ == "__main__":
    plt.show()
