# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mpatches.Wedge((0, 0), 1, 30, 270, fc='C1')
axs[0].add_patch(p)
p = mpatches.Wedge((2, 0), 1, 0, 360, width=0.3)
axs[0].add_patch(p)
wd = mpatches.Wedge((1, 2), 0.8, 200, 20, width=0.2, ec='k')
axs[0].add_patch(wd)
wd.set_theta1(180)
p = mpatches.Polygon([[3, 1], [4, 1], [4, 2.5]], closed=False, fill=False)
axs[0].add_patch(p)
po = mpatches.Polygon([[3, -1], [4, -1], [4, 0]])
axs[0].add_patch(po)
po.set_closed(False)
axs[0].autoscale_view()
p = mpatches.Arrow(0, 0, 1, 1)
axs[1].add_patch(p)
ar = mpatches.Arrow(2, 0, -1, 1, width=0.4, color='C3')
axs[1].add_patch(ar)
ar.set_data(x=2.5, dy=2)
pa = plt.Arrow(0, 2, 1, 0)
axs[1].add_patch(pa)
p = mpatches.FancyArrow(0, 3, 2, 0.5, width=0.1, length_includes_head=True, fc='C4')
axs[1].add_patch(p)
fa = mpatches.FancyArrow(0, 4, 2, 0, width=0.05, head_width=0.4, head_length=0.3, shape='left', overhang=0.2)
axs[1].add_patch(fa)
fa.set_data(dx=3, head_width=0.6)
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
