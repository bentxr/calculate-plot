# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(9, 3))
a[0].plot([1, 2], label='one')
a[0].plot([2, 1], label='two')
a[1].plot([1, 2], label='one')
a[1].plot([2, 1], label='two')
a[2].plot([1, 2], label='one')
a[2].plot([2, 1], label='two')
a[0].legend(prop={'family': 'serif', 'weight': 'bold'}, fontsize=20, title='t', title_fontproperties={'style': 'italic'})
a[1].legend(prop={'size': 6}, title='title', title_fontproperties={'size': 15, 'weight': 'bold'})
a[2].legend(prop='monospace:size=13', title='x', title_fontproperties='serif', title_fontsize=None)

if __name__ == "__main__":
    plt.show()
