# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 5))
axs[0, 0].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[0, 1].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[0, 2].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[1, 0].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[1, 1].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[1, 2].plot([-2, -1, 0, 1, 3], [-3, 1, 2, -1, 4])
axs[0, 0].spines.left.set_position('center')
axs[0, 0].spines.bottom.set_position('zero')
axs[0, 0].spines[['top', 'right']].set_visible(False)
axs[0, 1].spines['left'].set_position(('outward', 8))
axs[0, 1].spines['bottom'].set_position(('outward', -6.5))
axs[0, 1].spines.right.set_position(('outward', 5))
axs[0, 1].tick_params(right=True, labelright=True, top=True)
axs[0, 1].spines.top.set_position(['outward', 4])
axs[0, 2].spines.left.set_position(('data', 1))
axs[0, 2].spines.right.set_position(('data', 2))
axs[0, 2].spines.top.set_position(('data', 0.5))
axs[0, 2].spines.bottom.set_position(('data', -2))
axs[0, 2].set_xlabel('x')
axs[0, 2].set_ylabel('y')
axs[1, 0].spines.left.set_position(('axes', 0.25))
axs[1, 0].spines.right.set_position(('axes', 1.05))
axs[1, 0].spines.top.set_position(('axes', 0.9))
axs[1, 0].spines.bottom.set_position(('axes', -0.1))
axs[1, 0].set_title('t')
axs[1, 0].set_ylabel('y')
axs[1, 0].minorticks_on()
axs[1, 1].set_xscale('symlog')
axs[1, 1].spines.left.set_position('zero')
axs[1, 1].set_yscale('symlog')
axs[1, 1].spines.bottom.set_position(('data', 1))
axs[1, 2].spines.bottom.set_position(('outward', 10))
axs[1, 2].spines.left.set(position=('outward', 10), color='C3', linewidth=2)
axs[1, 2].grid(True)

if __name__ == "__main__":
    plt.show()
