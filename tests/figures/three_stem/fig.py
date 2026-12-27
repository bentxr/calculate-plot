# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 6])
a0 = fig.add_subplot(2, 3, 1, projection='3d')
a0.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9])
a1 = fig.add_subplot(2, 3, 2, projection='3d')
a1.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], linefmt='grey', markerfmt='D', basefmt='k--', bottom=-2, label='stems')
a1.legend()
a2 = fig.add_subplot(2, 3, 3, projection='3d')
a2.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], orientation='x', bottom=1)
a3 = fig.add_subplot(2, 3, 4, projection='3d')
a3.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], orientation='y', linefmt=':', axlim_clip=True)
a3.set_ylim(-0.2, 2)
a4 = fig.add_subplot(2, 3, 5, projection='3d')
a4.stem3D([1], [2], [3])
a4.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [float('nan'), 3.0, -1.0, 2.5, 0.7, 1.9], linefmt='C2-')
a5 = fig.add_subplot(2, 3, 6, projection='3d')
a5.scatter([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9])
a5.stem([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [0.1, 1, 10, 100, 1000, -5], bottom=0.01)
a5.set_zscale('log')

if __name__ == "__main__":
    plt.show()
