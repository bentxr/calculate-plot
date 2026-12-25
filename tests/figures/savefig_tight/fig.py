# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(5, 3))
axs[0].plot([1, 2, 5], [1, 3, 2])
axs[0].set_title('a title')
axs[0].set_ylabel('y')
plt.savefig('figure.pdf', bbox_inches='tight', pad_inches=0.4, dpi=120)

if __name__ == "__main__":
    plt.show()
