# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'figure.labelsize': 17,
    'figure.labelweight': 'bold',
})
fig, axs = plt.subplots(1, 2, figsize=(6, 3))
fig.supxlabel('big x')
fig.supylabel('big y')

if __name__ == "__main__":
    plt.show()
