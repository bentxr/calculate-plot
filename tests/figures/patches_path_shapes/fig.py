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

fig, axs = plt.subplots(1, 1, figsize=(6, 4))
s0 = mpath.Path.unit_circle()
s1 = mpath.Path.unit_rectangle()
s2 = mpath.Path.unit_regular_polygon(6)
s3 = mpath.Path.unit_regular_star(5)
s4 = mpath.Path.unit_regular_star(7, 0.3)
s5 = mpath.Path.unit_regular_asterisk(5)
s6 = mpath.Path.circle(center=(0.5, 0.5), radius=0.5)
s7 = mpath.Path.unit_circle_righthalf()
s8 = mpath.Path.arc(20, 200)
s9 = mpath.Path.arc(0, 90, 3)
s10 = mpath.Path.wedge(30, 120)
s11 = mpath.Path.wedge(30, 300, n=2)
s12 = mpath.Path.make_compound_path(s0, s1)
p = mpatches.PathPatch(s0, fc='C0', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s1, fc='C1', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s2, fc='C2', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s3, fc='C3', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s4, fc='C4', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s5, fc='C5', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s6, fc='C6', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s7, fc='C7', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s8, fc='C8', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s9, fc='C9', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s10, fc='C0', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s11, fc='C1', alpha=0.4)
axs.add_patch(p)
p = mpatches.PathPatch(s12, fc='C2', alpha=0.4)
axs.add_patch(p)
axs.autoscale_view()

if __name__ == "__main__":
    plt.show()
