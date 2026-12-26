# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].fill_between('x', 'lo', 'hi', data={'x': [0, 1, 2, 3], 'lo': [1, 0, 1, 2], 'hi': [3, 2, 4, 3], 'on': [True, True, False, True], 'c': ['r', 'g', 'b', 'k']})
axs[0, 1].fill_betweenx('x', 'lo', 'hi', where='on', data={'x': [0, 1, 2, 3], 'lo': [1, 0, 1, 2], 'hi': [3, 2, 4, 3], 'on': [True, True, False, True], 'c': ['r', 'g', 'b', 'k']})
axs[1, 0].hlines('x', 'lo', 'hi', colors='c', data={'x': [0, 1, 2, 3], 'lo': [1, 0, 1, 2], 'hi': [3, 2, 4, 3], 'on': [True, True, False, True], 'c': ['r', 'g', 'b', 'k']})
axs[1, 0].legend()
axs[1, 1].vlines('x', 'lo', 'hi', 'c', 'dashed', data={'x': [0, 1, 2, 3], 'lo': [1, 0, 1, 2], 'hi': [3, 2, 4, 3], 'on': [True, True, False, True], 'c': ['r', 'g', 'b', 'k']})
axs[1, 1].vlines('hi', 0, 1, data={'x': [0, 1, 2, 3], 'lo': [1, 0, 1, 2], 'hi': [3, 2, 4, 3], 'on': [True, True, False, True], 'c': ['r', 'g', 'b', 'k']}, label='heights')
axs[1, 1].legend()

if __name__ == "__main__":
    plt.show()
