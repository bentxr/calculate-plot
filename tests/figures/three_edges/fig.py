# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np
from mpl_toolkits.mplot3d import art3d

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'axes.grid': True,
})
fig = plt.figure(figsize=[8, 6], layout='tight')
hollow = art3d.Poly3DCollection([[[1, 1, 1], [3, 1, 2], [2, 3, 1.5]]], facecolors='none', alpha=0.5)
a0 = fig.add_subplot(2, 2, 1, projection='3d')
a0.errorbar([3, 4, 1.4], [2, 3, 1], [1, 1.5, 3], xerr=0.2, xlolims=[False, True, False], zerr=0.3, zuplims=True)
a0.set_xlabel('limits')
a1 = fig.add_subplot(2, 2, 2, projection='3d')
a1.add_collection3d(hollow)
a1.scatter([1, 2, 3, 2], [1, 2, 3, 1], [1, 2, 3, 3], c=['r', 'b', 'g', 'k'], label='four')
a1.legend(scatterpoints=4)
a2 = fig.add_subplot(2, 2, 3, projection='3d')
a2.bar3d([0, 2], [0, 1], 0, 1, 1, [1, 2], color='none', shade=False)
a2.bar([0, 1, 2], [1, 2, 3], zs=2, zdir='y', antialiased=False)
a2.scatter([1], [float('nan')], [1], c=[4.1], label='none')
a2.legend()
a3 = fig.add_subplot(2, 2, 4, projection='3d')
a3.plot_surface([[1, 2]], [[1, 1]], np.array([[1, 2]], dtype=np.float64))
a3.plot_trisurf([0.3, 2.1, 1.2, 2.6], [0.2, 0.4, 2.2, 1.9], [1, 2, 1.5, 0.4])
a3.voxels(np.array([[[True, False], [False, True]]], dtype=np.bool))

if __name__ == "__main__":
    plt.show()
