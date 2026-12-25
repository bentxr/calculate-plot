# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(5, 3), layout='constrained')
axs[0].plot([1, 2, 5], [1, 3, 2])
axs[0].set_title('a title')
axs[0].set_ylabel('y')
fig.set_constrained_layout_pads(w_pad=0.3, h_pad=0.1)
fig.savefig('figure', format='png', bbox_inches='tight', pad_inches='layout', orientation='landscape')

if __name__ == "__main__":
    plt.show()
