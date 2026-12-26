# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
a = axs[0, 0].table(cellText=[['1.25', 'two'], ['a long text here', '4']], colLabels=['A', 'B'], rowLabels=['first', 'second'], loc='center')
a.auto_set_font_size(False)
a.set_fontsize(13)
a.auto_set_column_width([-1, 0, 1])
b = axs[0, 1].table(cellText=[['1.25', 'two'], ['a long text here', '4']], loc='upper left')
b.scale(0.5, 2)
b.auto_set_column_width(col=1)
b.set_zorder(5)
c = axs[1, 0].table(cellText=[['1.25', 'two'], ['a long text here', '4']], colLabels=['A', 'B'], loc='center')
c.auto_set_font_size(value=False)
c.set_fontsize('small')
c.scale(xscale=0.7, yscale=1.5)
d = axs[1, 1].table(cellText=[['1.25', 'two'], ['a long text here', '4']], loc='bottom')
d.auto_set_font_size(False)
d.auto_set_font_size()
d.set_fontsize(30)

if __name__ == "__main__":
    plt.show()
