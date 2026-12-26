# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 3))
p0 = mpatches.Arc((0, -1500), 3000, 3000, theta1=0, theta2=180, lw=2)
axs[0].add_patch(p0)
axs[0].set_xlim(-1, 1)
axs[0].set_ylim(-1, 1)
p1 = mpatches.Arc((1300.5, 0.3), 2600, 3300, theta1=90, theta2=270, lw=2)
axs[1].add_patch(p1)
axs[1].set_xlim(-1, 1)
axs[1].set_ylim(-1, 1)

if __name__ == "__main__":
    plt.show()
