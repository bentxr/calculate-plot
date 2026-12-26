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
axs[0].plot([0, 1], [0, 1])
axs[1].plot([0, 2], [2, 0])
con = mpatches.ConnectionPatch((0.5, 0.5), (1, 1), 'data', axesA=axs[0], axesB=axs[1], color='r')
fig.add_artist(con)
con2 = mpatches.ConnectionPatch(xyA=(0.8, 0.2), coordsA='data', xyB=(0.2, 0.2), coordsB='axes fraction', axesA=axs[0], axesB=axs[1], arrowstyle='-|>', shrinkA=5, shrinkB=5, mutation_scale=20, fc='w')
axs[1].add_artist(con2)
k = mpatches.ConnectionPatch((0.3, 0.6), (0.0, 20), 'data', 'figure points', axesA=axs[0], arrowstyle='->', ec='C0')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (-5, 20), 'data', 'figure pixels', axesA=axs[0], arrowstyle='->', ec='C1')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (0.2, 0.95), 'data', 'figure fraction', axesA=axs[0], arrowstyle='->', ec='C2')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (0.30000000000000004, 20), 'data', 'axes points', axesA=axs[0], arrowstyle='->', ec='C3')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (-5, 20), 'data', 'axes pixels', axesA=axs[0], arrowstyle='->', ec='C4')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (0.5, 0.95), 'data', 'axes fraction', axesA=axs[0], arrowstyle='->', ec='C5')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (-5, 20), 'data', 'subfigure pixels', axesA=axs[0], arrowstyle='->', ec='C6')
axs[0].add_artist(k)
k = mpatches.ConnectionPatch((0.3, 0.6), (0.7000000000000001, 0.95), 'data', 'subfigure fraction', axesA=axs[0], arrowstyle='->', ec='C7')
axs[0].add_artist(k)
out = mpatches.ConnectionPatch((5, 5), (1, 1), 'data', axesB=axs[1])
axs[0].add_artist(out)
out2 = mpatches.ConnectionPatch((1.2, 1.2), (0.2, 0.5), 'data', ls=':')
axs[0].add_artist(out2)
out2.set_annotation_clip(False)

if __name__ == "__main__":
    plt.show()
