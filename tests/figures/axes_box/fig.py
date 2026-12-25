# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
axs[0, 2].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 1].plot([0, 1, 2], [1, 3, 2])
axs[1, 2].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].set_box_aspect(1)
axs[0, 0].set_facecolor('lightyellow')
axs[0, 1].set_box_aspect(0.5)
axs[0, 1].set_anchor('N')
axs[0, 1].set_fc(('red', 0.2))
axs[0, 2].set_aspect('equal')
axs[0, 2].set_anchor((0.1, 0.9))
axs[0, 2].set_axisbelow(True)
axs[0, 2].grid(True)
axs[1, 0].set_position([0.1, 0.1, 0.15, 0.3])
axs[1, 0].set_axisbelow(False)
axs[1, 0].grid(True, lw=4)
axs[1, 1].set_position([0.4, 0.2, 0.2, 0.2], which='original')
axs[1, 1].set_position([0, 0, 1, 1], which='active')
axs[1, 1].reset_position()
axs[1, 1].set_axisbelow('line')
axs[1, 2].set_box_aspect(2)
axs[1, 2].set_box_aspect(None)
axs[1, 2].set_aspect(1)
axs[1, 2].set_anchor('SW', share=True)

if __name__ == "__main__":
    plt.show()
