# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].scatter('a', 'b', c='k', s='s', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]})
axs[0, 0].scatter('a', 'c', color='red', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]})
axs[0, 0].legend()
axs[0, 1].bar('a', 'b', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]}, yerr='e', width=0.5, color='orange')
axs[1, 0].barh('a', 'c', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]}, height='k')
axs[1, 1].errorbar('a', 'b', yerr='e', xerr='e', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]}, fmt='o-')
axs[1, 1].errorbar('a', 'c', 'e', data={'a': [1, 2, 3, 4], 'b': [2, 4, 3, 5], 'c': [5, 3, 4, 1], 'k': [0.1, 0.4, 0.6, 0.9], 's': [20, 60, 120, 200], 'e': [0.2, 0.4, 0.1, 0.3], 'r': [1, 1, 2, 3]}, label='mine')
axs[1, 1].legend()

if __name__ == "__main__":
    plt.show()
