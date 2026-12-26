# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
q = mpath.Path([[0, 0], [1, 2], [2, 0], [3, 1], [3, 2], [4, 0], [0, 0]], [1, 3, 3, 4, 4, 4, 79])
p = mpatches.PathPatch(q, fc='C1', lw=2)
axs[0].add_patch(p)
open = mpath.Path([[0, 2], [1, 3], [2, 2]])
pp = mpatches.PathPatch(open, fill=False)
axs[0].add_patch(pp)
cl = mpath.Path([[2, 2], [3, 3], [4, 2], [2, 2]], closed=True)
p = mpatches.PathPatch(cl, capstyle='round', joinstyle='bevel', lw=6)
axs[0].add_patch(p)
axs[0].autoscale_view()
pp.set_path(cl)
pp.set_ec('r')
p = mpatches.StepPatch([1, 3, 2], [0, 1, 2, 3], fc='C2')
axs[1].add_patch(p)
st = mpatches.StepPatch([1, float('nan'), 2], [4, 5, 6, 7], orientation='horizontal', baseline=0.5, ec='k')
axs[1].add_patch(st)
s2 = mpatches.StepPatch([1, 2], [0, 1, 2], baseline=[3, 4])
axs[1].add_patch(s2)
s2.set_data(values=[2, 1])
s2.set_data(baseline=[4, 4])
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
