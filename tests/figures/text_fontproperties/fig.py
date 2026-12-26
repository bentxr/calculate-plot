# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.text(0.1, 0.8, 'dict', fontproperties={'family': 'serif', 'size': 20, 'weight': 'bold', 'style': 'italic'})
ax.text(0.1, 0.6, 'pattern', fontproperties='monospace-14:bold', size=9)
ax.text(0.1, 0.4, 'none', size=22, font=None)
ax.text(0.5, 0.4, 'font', font={'size': 'x-large', 'stretch': 'condensed'}, color='r')
ax.set_title('title', fontproperties={'size': 9}, weight='bold')
ax.set_xlabel('x label', font_properties={'family': 'cursive', 'variant': 'small-caps'})
fig.suptitle('above', fontproperties={'weight': 'heavy'})
ax.text(3, 0.5, 3.5)
n = ax.text(0.6, 0.6, 42)
n.set_fontproperties({'size': 30})
a = ax.annotate(7, (0.8, 0.8), font='serif:italic:size=17', xycoords='axes fraction', bbox={'pad': 2})
a.set_anncoords('figure fraction')
ax.set_xticks([0, 0.5, 1], ['a', 'b', 'c'], fontproperties={'size': 15})
ax.text(0.3, 0.2, '$x^2$', fontproperties={'math_fontfamily': 'cm', 'size': 18})

if __name__ == "__main__":
    plt.show()
