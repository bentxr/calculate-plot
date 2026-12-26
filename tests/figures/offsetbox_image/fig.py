# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(7, 5))
ax.set_xlim(0, 10)
ax.set_ylim(0, 10)
i1 = offsetbox.OffsetImage([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11]], zoom=10)
b1 = offsetbox.AnnotationBbox(i1, (2, 7))
ax.add_artist(b1)
i2 = offsetbox.OffsetImage([[[1.0, 0.0, 0.0], [0.0, 1.0, 0.0]], [[0.0, 0.0, 1.0], [1.0, 1.0, 0.0]]], zoom=20, interpolation='nearest')
b2 = offsetbox.AnnotationBbox(i2, (7, 7), xybox=(30, -30), boxcoords='offset points', pad=0.1, arrowprops={'arrowstyle': '->'})
ax.add_artist(b2)
i3 = offsetbox.OffsetImage([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11]], zoom=12.5, cmap='gray', norm='log', origin='lower', interpolation='bilinear', dpi_cor=False, alpha=0.6)
b3 = offsetbox.AnnotationBbox(i3, (3, 3), frameon=False)
ax.add_artist(b3)
i4 = offsetbox.OffsetImage([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11]], zoom=6, cmap='jet')
b4 = offsetbox.AnchoredOffsetbox('lower right', child=i4)
ax.add_artist(b4)

if __name__ == "__main__":
    plt.show()
