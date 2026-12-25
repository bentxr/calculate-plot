# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

with plt.rc_context({'savefig.facecolor': '0.8', 'axes.unicode_minus': False, 'font.family': 'monospace'}):
    plt.figure(figsize=(4, 3))
    plt.plot([-1, 2])
    plt.savefig('out.png', dpi=80)

if __name__ == "__main__":
    plt.show()
