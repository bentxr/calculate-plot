# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=0.4, errorevery=2, capsize=3)
axs[0, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], yerr=0.4, xerr=[0.3, 0.4, 0.2, 0.5, 0.6, 0.3], errorevery=(1, 3))
axs[0, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=[0.3, 0.4, 0.2, 0.5, 0.6, 0.3], errorevery=[True, False, False, True, True, False])
axs[0, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], yerr=[0.3, 0.4, 0.2, 0.5, 0.6, 0.3], errorevery=[0, -1, 2], uplims=[True, True, False, True, True, False], capsize=2)
axs[1, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=0.4, elinestyle='--')
axs[1, 0].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], yerr=0.4, xerr=0.1, elinestyle=':', elinewidth=2)
axs[1, 1].errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], yerr=0.4, errorevery=(-3, 1), fmt='none')

if __name__ == "__main__":
    plt.show()
