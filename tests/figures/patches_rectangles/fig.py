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
p = mpatches.Rectangle((0, 0), 2, 1, angle=20, fc='C0')
axs[0].add_patch(p)
p = mpatches.Rectangle((2, 2), 2, 1, angle=45, rotation_point='center', fc='C1', ec='k')
axs[0].add_patch(p)
p = mpatches.Rectangle((-1, 3), 1, 1, angle=-30, rotation_point=(0, 3), fill=False)
axs[0].add_patch(p)
pr = plt.Rectangle((4, 0), -1, 1, color='C3')
axs[0].add_patch(pr)
pr.set_angle(10)
p = mpatches.Rectangle((0, 0), 0, 0)
axs[1].add_patch(p)
p = mpatches.RegularPolygon((1, 1), 5, radius=1, fc='C2')
axs[1].add_patch(p)
p = mpatches.RegularPolygon((3, 1), numVertices=3, radius=0.8, orientation=0.5, ec='r')
axs[1].add_patch(p)
p = mpatches.RegularPolygon((2, 3), 20, radius=0.8)
axs[1].add_patch(p)
p = mpatches.CirclePolygon((4, 3), 0.7, fc='C5')
axs[1].add_patch(p)
p = mpatches.CirclePolygon((5, 1), radius=0.7, resolution=7, fc='C6')
axs[1].add_patch(p)
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
