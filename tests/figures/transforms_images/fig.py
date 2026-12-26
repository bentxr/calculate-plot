# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 7))
t = mtransforms.Affine2D()
t.rotate_deg(30)
axs[0, 0].imshow([[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[0, 0].transData)
axs[0, 0].set_xlim(-4, 4)
axs[0, 0].set_ylim(-2, 5)
axs[0, 1].imshow([[0, 1, 2], [3, 4, 5], [6, 7, 8]], extent=[0.1, 0.6, 0.2, 0.9], transform=axs[0, 1].transAxes, interpolation='bilinear')
k = mtransforms.Affine2D()
k.skew_deg(30, 15)
axs[1, 0].imshow([[0, 1, 2], [3, 4, 5], [6, 7, 8]], origin='lower', interpolation='nearest', transform=k + axs[1, 0].transData)
axs[1, 0].set_xlim(-2, 6)
axs[1, 0].set_ylim(-2, 6)
axs[1, 1].pcolormesh([[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[1, 1].transData)

if __name__ == "__main__":
    plt.show()
