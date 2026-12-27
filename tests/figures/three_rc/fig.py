# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'axes3d.automargin': True,
    'axes.zmargin': 0.2,
    'axes3d.grid': True,
    'axes3d.xaxis.panecolor': '#ffcccc',
    'axes3d.yaxis.panecolor': [0.8, 1.0, 0.8, 0.4],
    'axes3d.zaxis.panecolor': 'lightblue',
    'grid.color': 'green',
    'grid.linestyle': ':',
    'grid.linewidth': 1.2,
    'axes.linewidth': 1.5,
    'xtick.major.width': 2,
    'ytick.major.width': 0.5,
    'axes.edgecolor': 'navy',
})
fig = plt.figure(figsize=[8, 4], layout='constrained')
a = fig.add_subplot(1, 2, 1, projection='3d', proj_type='ortho')
a.set_xlim(0, 10)
a.set_yscale('log')
a.set_ylim(1, 100)
a.set_xlabel('x label')
b = fig.add_subplot(1, 2, 2, projection='3d')
b.set_aspect('equalxy', adjustable='datalim')
b.set_title('b')

if __name__ == "__main__":
    plt.show()
