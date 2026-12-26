# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(9, 4))
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0].text(0.5, 0.9, 'axes', transform=axs[0].transAxes, ha='center')
axs[0].text(0.02, 0.02, 'figure', transform=fig.transFigure)
o = mtransforms.offset_copy(axs[0].transData, fig=fig, x=10, y=5, units='points')
p = mtransforms.offset_copy(axs[0].transData, fig=fig, x=10, y=-15, units='points')
axs[0].text(2, 3, 'above', transform=o, color='r')
axs[0].text(2, 3, 'below', transform=p, rotation=20)
d = mtransforms.offset_copy(axs[0].transData, x=30, y=30, units='dots')
axs[0].text(1, 1, 'dots', transform=d)
i = mtransforms.offset_copy(axs[0].transData, fig, 0.5, 0.25)
axs[0].text(1, 1, 'inches', transform=i)
b = mtransforms.blended_transform_factory(axs[1].transData, axs[1].transAxes)
axs[1].text(2, 0.95, 'blend', transform=b, bbox={'fc': 'w'})
fig.text(0.75, 0.5, 'on the axes', transform=axs[1].transAxes)
r = mtransforms.Affine2D()
r.rotate_deg(30)
axs[1].text(2, 1, 'turned', rotation=10, transform=r + axs[1].transData, transform_rotates_text=True)

if __name__ == "__main__":
    plt.show()
