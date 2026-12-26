# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'image.composite_image': False,
    'svg.id': 'an_id',
})
fig, a = plt.subplots(1, 1)
a.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], extent=(0, 2, 0, 2))
a.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], extent=(2, 4, 0, 2))
a.set_xlim(0, 4)
a.plot([1, 2], [1, 2])

if __name__ == "__main__":
    plt.show()
