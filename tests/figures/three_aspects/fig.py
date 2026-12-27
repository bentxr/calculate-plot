# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 9])
a0 = fig.add_subplot(3, 3, 1, projection='3d')
a0.set_xlim(0, 3)
a0.set_ylim(0, 2)
a0.set_aspect('equal')
a1 = fig.add_subplot(3, 3, 2, projection='3d')
a1.set_xlim(0, 3)
a1.set_ylim(0, 2)
a1.set_aspect('equal', adjustable='datalim')
a2 = fig.add_subplot(3, 3, 3, projection='3d')
a2.set_zlim(0, 3)
a2.set_aspect('equalxz')
a3 = fig.add_subplot(3, 3, 4, projection='3d')
a3.set_zlim(0, 3)
a3.set_aspect('equalyz', adjustable='datalim')
a4 = fig.add_subplot(3, 3, 5, projection='3d')
a4.set_xlim(0, 3)
a4.set_aspect('equalxy', adjustable='datalim')
a4.set_ylim(0, 9)
a4.set_aspect('auto', adjustable='datalim')
a5 = fig.add_subplot(3, 3, 6, projection='3d')
a5.axis('equal')
a6 = fig.add_subplot(3, 3, 7, projection='3d')
a6.axis([1, 2, 3, 4, 5, 6])
a6.set_aspect('equal')
a6.set_aspect('auto')
a7 = fig.add_subplot(3, 3, 8, projection='3d')
a7.axis(xmin=-3, zmax=4)
a7.axis('scaled')
a8 = fig.add_subplot(3, 3, 9, projection='3d')
a8.margins(0.2)
a8.axis('tight')

if __name__ == "__main__":
    plt.show()
