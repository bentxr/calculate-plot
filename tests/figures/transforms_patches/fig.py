# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(9, 4))
t = mtransforms.Affine2D()
t.rotate_deg_around(2, 2, 45)
r = mpatches.Rectangle((1, 1), 2, 2, alpha=0.5)
r.set_transform(t + axs[0].transData)
axs[0].add_patch(r)
tx = axs[0].get_xaxis_transform()
q = mpatches.Rectangle((3, 0), 1, 1, transform=tx, color='y')
axs[0].add_patch(q)
axs[0].autoscale_view()
axs[1].bar([1, 2, 3], [3, 2, 1], transform=t + axs[1].transData)
axs[1].fill([0, 1, 1], [0, 0, 1], transform=axs[1].transAxes, alpha=0.3)

if __name__ == "__main__":
    plt.show()
