# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(4.0, 3.0))
fig.text(0.05, 0.9, 'office fluffy AVATAR To')
fig.text(0.05, 0.8, 'café ß ÿ αβγ Жд −∞')
fig.text(0.05, 0.7, 'x̣̂ ẹ́ q̈')
fig.text(0.05, 0.6, '你 𐌰')
fig.text(0.05, 0.5, '(a) back\\slash')
fig.text(0.05, 0.4, 'سلام abc')
fig.text(0.05, 0.3, 'fi off AV', fontfeatures=['-kern', '-liga'])

if __name__ == "__main__":
    plt.show()
