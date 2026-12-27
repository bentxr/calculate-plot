# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2)
n0 = colors.PowerNorm(0.5)
m0 = axs[0, 0].imshow([[float('nan'), float('nan')], [float('nan'), float('nan')]], norm=n0)
fig.colorbar(m0, ax=axs[0, 0])
n1 = colors.TwoSlopeNorm(2)
m1 = axs[0, 1].imshow([[float('nan'), float('nan')], [float('nan'), float('nan')]], norm=n1)
fig.colorbar(m1, ax=axs[0, 1])
n2 = colors.CenteredNorm(vcenter=3)
m2 = axs[1, 0].imshow([[float('nan'), float('nan')], [float('nan'), float('nan')]], norm=n2)
fig.colorbar(m2, ax=axs[1, 0])
n3 = colors.Normalize(clip=True)
m3 = axs[1, 1].imshow([[float('nan'), float('nan')], [float('nan'), float('nan')]], norm=n3)
fig.colorbar(m3, ax=axs[1, 1])

if __name__ == "__main__":
    plt.show()
