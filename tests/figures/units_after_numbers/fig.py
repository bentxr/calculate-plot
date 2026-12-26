# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].pcolormesh([[6.7, 8.4, 8.8, 6.5]])
axs[0, 0].plot(['one', 'two'], [1, 2])
axs[0, 1].contour([-2, -1.2, -0.4, 0.4, 1.2, 2], [-2, -1.2, -0.4, 0.4, 1.2, 2], [[0.000335, 0.004339, 0.01559, 0.015521, 0.004221, 0.00029], [0.004339, 0.056072, 0.200783, 0.19638, 0.048538, 0.001431], [0.01559, 0.200783, 0.706308, 0.627875, 0.066561, -0.036211], [0.015521, 0.19638, 0.627875, 0.239397, -0.468424, -0.241053], [0.004221, 0.048538, 0.066561, -0.468424, -0.866982, -0.349115], [0.00029, 0.001431, -0.036211, -0.241053, -0.349115, -0.135]])
axs[0, 1].scatter([1, 2], ['p', 'q'])
axs[1, 0].errorbar([4.438, 5], [0.5, 0.7], yerr=0.4)
axs[1, 0].scatter(['three'], [1.414])
axs[1, 1].plot([3, 4], [1, 2])
axs[1, 1].bar(['a', 'b'], [1, 3])
axs[1, 1].bar(['b', 'c'], [2, 1])

if __name__ == "__main__":
    plt.show()
