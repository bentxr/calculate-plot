# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mpatches.Arc((0.5, 0.5), 0.6, 0.4, theta1=20, theta2=200, color='r', lw=3)
axs[0].add_patch(p)
a = mpatches.Arc((0.5, 0.5), 0.9, 0.9, angle=15, theta1=300, theta2=60)
axs[0].add_patch(a)
p = mpatches.Arc((0.2, 0.2), 0.3, 0.1)
axs[0].add_patch(p)
p = mpatches.Arc((0.8, 0.2), 0.3, 0.2, theta1=0, theta2=360, ls=':')
axs[0].add_patch(p)
a.set_width(0.5)
a.set_ec('b')
p = mpatches.Arc((0, -10), 20, 20, theta1=0, theta2=180)
axs[1].add_patch(p)
p = mpatches.Arc((0.001, 0), 4, 2, angle=10, theta1=30, theta2=310, ec='g')
axs[1].add_patch(p)
axs[1].set_xlim(-1e-05, 1e-05)
axs[1].set_ylim(-1e-05, 1e-05)
axs[1].ticklabel_format(useOffset=False)

if __name__ == "__main__":
    plt.show()
