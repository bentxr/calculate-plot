# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(11, 3.5))
a[0].plot(['a', 'b', 'c'], [1, 2.5, 2])
a[0].text('b', 2, 'here')
a[0].annotate('there', xy=('c', 2), xytext=('a', 2.2), arrowprops={'arrowstyle': '->'})
a[0].arrow('a', 1, 1, 0.5)
a[1].broken_barh([(1, 2), (4, 1)], ('row', 0.5))
a[1].broken_barh([(2, 2)], ('row 2', 0.4), align='center')
a[1].broken_barh([(2, 2)], ('row 4', 0.1), align='center')
a[2].plot(['a', 'b', 'c'], [1, 2.5, 2])
a[2].set_xticks(['a', 'c'], labels=['A', 'C'])
a[2].set_yticks([1, 2])

if __name__ == "__main__":
    plt.show()
