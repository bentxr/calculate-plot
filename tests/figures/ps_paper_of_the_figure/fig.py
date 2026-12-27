# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'ps.papersize': 'figure',
    'savefig.orientation': 'landscape',
})
fig, ax = plt.subplots()
ax.plot([1, 3, 2])
ax.set_xlabel('$x_1^2$ (m)')
fig.savefig('figure', bbox_inches='tight', pad_inches=0.3)

if __name__ == "__main__":
    plt.show()
