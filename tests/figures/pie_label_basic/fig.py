# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(7.2, 6))
p = axs[0, 0].pie([15, 30, 45, 10])
axs[0, 0].pie_label(p, ['Frogs', 'Hogs', 'Dogs', 'Logs'])
axs[0, 0].pie_label(p, '{absval:d}\n{frac:.1%}', distance=1.2)
q = axs[0, 1].pie([1.5, 2.5, 3], explode=[0, 0.1, 0], startangle=30)
axs[0, 1].pie_label(q, '{absval}', rotate=True, textprops={'color': 'w', 'size': 12, 'weight': 'bold'})
axs[0, 1].pie_label(q, ['a', 'b', 'c'], distance=1.1, rotate=True)
r = axs[1, 0].pie([0.2, 0.3], normalize=False)
axs[1, 0].pie_label(r, '{frac:.0%}', alignment='outer', distance=0.5, textprops={'ha': 'center', 'rotation': 45})
axs[1, 1].pie([3, 2, 1], labels=['x', 'y', 'z'], autopct='%.0f', textprops={'color': 'C3', 'fontsize': 14}, wedgeprops={'width': 0.4, 'edgecolor': 'w', 'lw': 2})

if __name__ == "__main__":
    plt.show()
