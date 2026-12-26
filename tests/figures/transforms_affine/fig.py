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

fig, axs = plt.subplots(1, 2, figsize=(9, 4))
v = mtransforms.Affine2D.from_values(1, 0.2, 0.1, 1, 0.5, 0.5)
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=v + axs[0].transData)
t = mtransforms.Affine2D()
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=t + axs[0].transData)
t.translate(0.5, -1)
m = mtransforms.Affine2D(np.array([[1, 0, 2], [0, 2, 0], [0, 0, 1]], dtype=np.float64))
mi = m.inverted()
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=m + mi + axs[1].transData)
k = mtransforms.Affine2D()
k.skew(0.2, 0.1)
k.rotate_around(1, 1, 0.4)
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=k + axs[1].transData)
k.clear()
k.scale(0.5)
k.set(m)
z = mtransforms.IdentityTransform()
axs[1].text(300, 200, 'pixels', transform=z)

if __name__ == "__main__":
    plt.show()
