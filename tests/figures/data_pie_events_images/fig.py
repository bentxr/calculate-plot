# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(8, 6))
axs[0, 0].pie('n', explode='ex', labels='lab', colors='col', data={'n': [3, 2, 5], 'lab': ['one', 'two', 'three'], 'ex': [0, 0.1, 0], 'col': ['tab:red', 'tab:green', 'tab:blue'], 'pos': [[1, 2, 4], [3, 5], [2, 6]], 'off': [1, 2, 4], 'lens': [0.5, 1, 0.8]})
axs[0, 1].eventplot('pos', lineoffsets='off', linelengths='lens', colors='col', data={'n': [3, 2, 5], 'lab': ['one', 'two', 'three'], 'ex': [0, 0.1, 0], 'col': ['tab:red', 'tab:green', 'tab:blue'], 'pos': [[1, 2, 4], [3, 5], [2, 6]], 'off': [1, 2, 4], 'lens': [0.5, 1, 0.8]})
axs[0, 2].imshow('z', data={'z': [[1, 2, 3], [2, 4, 6], [1, 5, 9]], 'x': [0, 1, 2], 'm': [1, 3, 2], 'n': [2, 1, 3]})
axs[1, 0].contourf('x', 'x', 'z', data={'z': [[1, 2, 3], [2, 4, 6], [1, 5, 9]], 'x': [0, 1, 2], 'm': [1, 3, 2], 'n': [2, 1, 3]})
axs[1, 1].pcolormesh('x', 'x', 'z', data={'z': [[1, 2, 3], [2, 4, 6], [1, 5, 9]], 'x': [0, 1, 2], 'm': [1, 3, 2], 'n': [2, 1, 3]})
axs[1, 2].stackplot('x', 'm', 'n', data={'z': [[1, 2, 3], [2, 4, 6], [1, 5, 9]], 'x': [0, 1, 2], 'm': [1, 3, 2], 'n': [2, 1, 3]})

if __name__ == "__main__":
    plt.show()
