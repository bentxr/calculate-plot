# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3, figsize=(10, 5))
i1 = a[0, 0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b1 = fig.colorbar(i1, ax=a[0, 0])
b1.set_label('a label', loc='top', color='r', fontsize=12)
i2 = a[0, 1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=a[0, 1])
b2.set_ticks([0, 6, 12])
i3 = a[0, 2].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(i3, ax=a[0, 2], orientation='horizontal')
b3.set_ticks([0, 6, 12], labels=['low', 'mid', 'high'], rotation=30)
b3.set_label('across', loc='left')
i4 = a[1, 0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b4 = fig.colorbar(i4, ax=a[1, 0], ticks=[2, 4, 6])
b4.set_ticklabels(['two', 'four', 'six'], color='b')
b4.ax.set_title('T')
i5 = a[1, 1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b5 = fig.colorbar(i5, ax=a[1, 1])
b5.minorticks_on()
b5.ax.tick_params(labelsize=6, which='major')
b5.ax.yaxis.set_ticks_position('left')
i6 = a[1, 2].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b6 = fig.colorbar(i6, ax=a[1, 2], orientation='horizontal')
b6.minorticks_on()
b6.minorticks_off()
b6.ax.xaxis.label.set_text('through its axis')

if __name__ == "__main__":
    plt.show()
