# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import axes_divider
from mpl_toolkits.axes_grid1 import axes_size

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2)
axs[0].imshow([[0, 1, 2, 3, 4], [5, 6, 7, 8, 9], [10, 11, 12, 13, 14], [15, 16, 17, 18, 19]])
axs[1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11], [12, 13, 14, 15], [16, 17, 18, 19]])
x1 = axes_size.AxesX(axs[0])
x2 = axes_size.AxesX(axs[1])
y1 = axes_size.AxesY(axs[0])
y2 = axes_size.AxesY(axs[1])
pad = axes_size.Fixed(0.5)
one = axes_size.Scaled(1)
box = axes_divider.VBoxDivider(fig, 1, 2, 2, anchor='E', horizontal=[x1, one, x2], vertical=[y1, pad, y2])
l1 = box.new_locator(0)
l2 = box.new_locator(2, None)
axs[0].set_axes_locator(l1)
axs[1].set_axes_locator(l2)

if __name__ == "__main__":
    plt.show()
