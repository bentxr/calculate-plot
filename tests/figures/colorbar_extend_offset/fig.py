# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 4, figsize=(10.0, 4.0))
a = axs[0].imshow([[1.0, 2000000.0], [-500000.0, 3.0]])
fig.colorbar(a, extend='both', cax=axs[3])
axs[3].set_title('over')
b = axs[1].imshow([[1.0, 2000000.0], [-500000.0, 3.0]])
fig.colorbar(b, extend='min')
c = axs[2].imshow([[1.0, 2000000.0], [-500000.0, 3.0]])
fig.colorbar(c, extend='both')

if __name__ == "__main__":
    plt.show()
