# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[8, 8])
a1 = fig.add_subplot(2, 2, 1, projection='3d')
a1.set_xlabel('x')
a1.set_ylabel('a longer label')
a1.set_zlabel('height', labelpad=10)
a1.set_title('Title')
a2 = fig.add_subplot(2, 2, 2, projection='3d')
a2.set_xlim(10, -5)
a2.set_ylim(1000000.0, 1000010.0)
a2.set_zlim(1e-07, 5e-07)
a3 = fig.add_subplot(2, 2, 3, projection='3d')
a3.set_xticks([0, 0.5, 1])
a3.set_yticks([0.2, 0.4], labels=['one', 'two'])
a3.set_zticks([])
a3.grid(False)
a4 = fig.add_subplot(2, 2, 4, projection='3d')
a4.set_xlim(1, 1000)
a4.set_xscale('log')
a4.set_zscale('symlog')
a4.set_zlim(-100, 100)
a4.set_facecolor('lightyellow')

if __name__ == "__main__":
    plt.show()
