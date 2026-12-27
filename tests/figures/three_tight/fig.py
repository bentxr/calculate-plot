# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[7, 5])
a0 = fig.add_subplot(2, 2, 1, projection='3d')
a0.set(xlabel='the x label', ylabel='y', zlabel='the z label', title='one')
a1 = fig.add_subplot(2, 2, 2, projection='3d')
a1.set_zlim(1000000.0, 1000010.0)
a1.view_init(60, 20)
a1.set_title('two')
a2 = fig.add_subplot(2, 2, 3, projection='3d')
a2.set_axis_off()
a3 = fig.add_subplot(2, 2, 4, projection='3d')
a3.xaxis.set_ticks_position('both')
a3.set_ylabel('one that is quite long', labelpad=20)
a3.set_xticklabels([])
fig.tight_layout()

if __name__ == "__main__":
    plt.show()
