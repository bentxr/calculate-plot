# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(7, 5))
p = mpatches.FancyBboxPatch((0.0, 0.0), 0.8, 0.5, boxstyle='square,pad=0.15', fc='C0', ec='k', mutation_aspect=1)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((1.5, 0.0), 0.8, 0.5, boxstyle='circle,pad=0.15', fc='C1', ec='k', mutation_aspect=0.7)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((3.0, 0.0), 0.8, 0.5, boxstyle='ellipse,pad=0.15', fc='C2', ec='k', mutation_aspect=None)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((4.5, 0.0), 0.8, 0.5, boxstyle='larrow,pad=0.15', fc='C3', ec='k', mutation_aspect=1)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((0.0, 1.5), 0.8, 0.5, boxstyle='rarrow,pad=0.15', fc='C4', ec='k', mutation_aspect=0.7)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((1.5, 1.5), 0.8, 0.5, boxstyle='darrow,pad=0.15', fc='C5', ec='k', mutation_aspect=None)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((3.0, 1.5), 0.8, 0.5, boxstyle='round,pad=0.15', fc='C6', ec='k', mutation_aspect=1)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((4.5, 1.5), 0.8, 0.5, boxstyle='round4,pad=0.15', fc='C7', ec='k', mutation_aspect=0.7)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((0.0, 3.0), 0.8, 0.5, boxstyle='sawtooth,pad=0.15', fc='C8', ec='k', mutation_aspect=None)
axs.add_patch(p)
p = mpatches.FancyBboxPatch((1.5, 3.0), 0.8, 0.5, boxstyle='roundtooth,pad=0.15', fc='C9', ec='k', mutation_aspect=1)
axs.add_patch(p)
bb = mpatches.FancyBboxPatch((3, 3), 0.8, 0.5)
axs.add_patch(bb)
bb.set_boxstyle('round', pad=0.1, rounding_size=0.2)
bb.set_mutation_scale(1.5)
bb.set_mutation_aspect(0.8)
bb.set_bounds(3.1, 3.1, 1, 0.6)
bb.set_width(1.1)
bb.set_height(0.5)
bb.set_x(3.2)
bb.set_y(3.2)
bs = mpatches.BoxStyle('Round', pad=0.2)
p = mpatches.FancyBboxPatch((4.8, 3), 0.5, 0.5, bs, fc='none')
axs.add_patch(p)
axs.set(xlim=(-1, 7), ylim=(-1, 5))

if __name__ == "__main__":
    plt.show()
