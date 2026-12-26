# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(12, 11))
t = mtransforms.Affine2D()
t.rotate_deg(20)
t.scale(1.5, 1)
axs[0, 0].errorbar([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], yerr=0.5, xerr=0.2, capsize=4, fmt='o-', transform=t + axs[0, 0].transData)
axs[0, 1].barbs([0.2, 0.6], [0.3, 0.6], [10, 40], [20, -15], transform=axs[0, 1].transAxes)
axs[0, 2].streamplot([0, 1, 2], [0, 1, 2], np.array([[1, 1, 1], [1, 2, 1], [1, 1, 1]], dtype=np.float64), np.array([[0, 1, 0], [1, 0, 1], [0, 1, 0]], dtype=np.float64), transform=t + axs[0, 2].transData)
axs[1, 0].axline((0, 0), (1, 1), transform=axs[1, 0].transAxes, color='r')
axs[1, 0].axline((0.5, 0.5), slope=2, transform=axs[1, 0].transAxes)
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
cs = axs[1, 1].contour([[1, 2, 3], [1, 2, 3], [1, 2, 3]], [[1, 1, 1], [2, 2, 2], [3, 3, 3]], [[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[1, 1].transData)
axs[1, 1].clabel(cs)
l = axs[1, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
l[0].set_transform(t + axs[1, 2].transData)
x = axs[1, 2].text(1, 1, 'moved')
x.set_transform(axs[1, 2].transAxes)
x.set_position((0.5, 0.1))
axs[2, 0].hist([1, 2, 2, 3], transform=t + axs[2, 0].transData, color='g')
axs[2, 0].step([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=t + axs[2, 0].transData)
k1 = axs[2, 1].get_xaxis_transform(which='tick1')
k2 = axs[2, 1].get_yaxis_transform(which='tick2')
axs[2, 1].spines.bottom.set_position(('outward', 8))
axs[2, 1].plot([0, 1], [0, 0], 'o', transform=k1, clip_on=False)
axs[2, 1].plot([1], [0.5], 's', transform=k2, clip_on=False)
axs[2, 1].stairs([1, 2, 3], transform=t + axs[2, 1].transData)
cc = mtransforms.composite_transform_factory(t, axs[2, 2].transData)
axs[2, 2].fill_betweenx([0, 1, 2], [0, 1, 0], [2, 2, 2], transform=cc)
ci = cc.inverted()
z = mtransforms.IdentityTransform()
axs[2, 2].scatter([900, 950], [100, 150], transform=z, c='r')
axs[2, 2].scatter([1000], [100], transform=None)
t.translate(0.5, 0.5)
tf = t.frozen()
tf.scale(9)

if __name__ == "__main__":
    plt.show()
