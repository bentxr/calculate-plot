# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(5, 4))
c1 = mpatches.Circle((0.2, 0.2), 0.1, fc='C1')
axs.add_patch(c1)
r1 = mpatches.Rectangle((0.6, 0.6), 0.2, 0.2, fc='C2')
axs.add_patch(r1)
p = mpatches.FancyArrowPatch((0.2, 0.2), (0.7, 0.7), patchA=c1, patchB=r1, shrinkA=0, shrinkB=5, arrowstyle='->', mutation_scale=20)
axs.add_artist(p)
w2 = mpatches.FancyArrowPatch((0.2, 0.2), (0.7, 0.7), connectionstyle='arc3,rad=0.4', arrowstyle='wedge', mutation_scale=20)
axs.add_patch(w2)
w2.set_patchA(c1)
w2.set_patchB(r1)
axs.annotate('text', (0.2, 0.2), (0.2, 0.8), arrowprops={'arrowstyle': '->', 'patchB': c1, 'shrinkB': 2})

if __name__ == "__main__":
    plt.show()
