# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 2, figsize=(6, 3), layout='constrained')
a[0].set_title("This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True)
a[1].set_ylabel("This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True)

if __name__ == "__main__":
    plt.show()
