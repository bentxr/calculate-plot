# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(4, 3))
p = mpatches.Arc((0, -500000), 1000000, 1000000, theta1=0, theta2=180, lw=2)
axs.add_patch(p)
p = mpatches.Arc((300000, 0), 600000, 900000, theta1=100, theta2=260, ec='r')
axs.add_patch(p)
axs.set_xlim(-1, 1)
axs.set_ylim(-1, 1)

if __name__ == "__main__":
    plt.show()
