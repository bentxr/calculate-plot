# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(9, 6))
axs[0, 0].plot([0, 1], [0, 1], transform=axs[0, 0].transAxes, color='r')
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
tx = axs[0, 0].get_xaxis_transform()
axs[0, 0].plot([1, 3, 3], [0.2, 0.2, 0.9], 'g--', transform=tx)
t = mtransforms.Affine2D()
t.rotate_deg(30)
t.translate(1, 2)
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], 'o-', transform=t + axs[0, 1].transData)
s = mtransforms.ScaledTranslation(0.041666666666666664, -0.041666666666666664, fig.dpi_scale_trans)
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], lw=3)
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], lw=3, color='0.6', zorder=0, transform=axs[1, 0].transData + s)
axs[1, 1].set_yscale('log')
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [1, 10, 50, 100, 300, 1000])
ty = axs[1, 1].get_yaxis_transform()
axs[1, 1].plot([0, 1], [20, 20], transform=ty)
u = mtransforms.Affine2D()
u.scale(1, 2)
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [1, 10, 50, 100, 300, 1000], transform=u + axs[1, 1].transData)

if __name__ == "__main__":
    plt.show()
