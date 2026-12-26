# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
t = axs[0].text(0.2, 0.5, 'before')
t.set_text('after $x^2$')
t.set_color('g')
t.set_fontsize(16)
t.set_rotation(30)
t.set_ha('center')
t.set_position((0.5, 0.4))
t.set_bbox({'facecolor': 'w', 'edgecolor': 'r'})
ti = axs[0].set_title('title')
ti.set_fontweight('bold')
ti.set(color='b', size=14)
xl = axs[0].set_xlabel('x label')
xl.set_fontstyle('italic')
xl.set_x(0.1)
xl.set_backgroundcolor('y')
an = axs[1].annotate('note', (0.8, 0.8), xytext=(0.2, 0.2), arrowprops={'arrowstyle': '->'})
an.set_text('other')
an.set_fontfamily('monospace')
an.set_va('top')
an.set_alpha(0.6)
su = fig.suptitle('sup')
su.set_color('r')
su.set_y(0.95)
ft = fig.text(0.5, 0.02, 'foot')
ft.set_size(6)
rt = plt.title('right', loc='right')
rt.set_linespacing(2)
rt.set_text('two\nlines')

if __name__ == "__main__":
    plt.show()
