# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'mathtext.fontset': 'custom',
    'mathtext.fallback': 'stix',
})
fig, a = plt.subplots(1, 1)
a.text(0.1, 0.5, '$x \\frown y$', size=20)

if __name__ == "__main__":
    plt.show()
