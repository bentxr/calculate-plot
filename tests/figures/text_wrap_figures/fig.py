# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(7, 4))
sa, sb = fig.subfigures(1, 2)
sa.text(0.3, 0.7, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True, ha='left')
sa.text(0.7, 0.4, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True, ha='right', rotation=30)
sb.text(0.5, 0.7, 'This is a very $\\overline{\\mathrm{long}}$ line of Mathtext, \\$5 and more.', size=20, wrap=True, ha='center')
sb.text(0.95, 0.3, 'Alonglineoftexttowrap', wrap=True)
sb.text(0.0, 0.1, 'non wrapped', wrap=True)
sb.suptitle("This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True)

if __name__ == "__main__":
    plt.show()
